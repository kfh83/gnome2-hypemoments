/* acme-volume-pulse.c - PulseAudio/PipeWire backend for AcmeVolume. */

#include <config.h>
#include "acme-volume-pulse.h"

#include <string.h>
#include <pulse/glib-mainloop.h>
#include <pulse/pulseaudio.h>

#define RECONNECT_SECONDS 2

struct _AcmeVolumePulsePrivate {
	pa_glib_mainloop *loop;
	pa_context *context;
	guint reconnect_id;

	char *default_sink_name;
	uint32_t sink_index;
	pa_cvolume sink_volume;
	gboolean sink_mute;
	gboolean have_sink;

	gboolean reading;
	gboolean read_again;
	gboolean got_sink_in_scan;
	guint32 pending_changes;
};

G_DEFINE_TYPE (AcmeVolumePulse, acme_volume_pulse, ACME_TYPE_VOLUME)

static void read_default_sink (AcmeVolumePulse *self);
static void connect_to_server (AcmeVolumePulse *self);

static void
finish_op (pa_operation *op)
{
	if (op != NULL)
		pa_operation_unref (op);
}

static void
sink_list_cb (pa_context *ctx, const pa_sink_info *info, int eol, void *userdata)
{
	AcmeVolumePulse *self = ACME_VOLUME_PULSE (userdata);
	AcmeVolumePulsePrivate *priv = self->priv;

	if (eol > 0) {
		if (!priv->got_sink_in_scan && priv->pending_changes == 0)
			priv->have_sink = FALSE;
		priv->reading = FALSE;
		if (priv->read_again && !priv->pending_changes) {
			priv->read_again = FALSE;
			read_default_sink (self);
		}
		return;
	}
	if (eol < 0) {
		priv->reading = FALSE;
		return;
	}
	if (info == NULL)
		return;

	if (priv->pending_changes == 0 && !priv->got_sink_in_scan) {
		g_free (priv->default_sink_name);
		priv->default_sink_name = g_strdup (info->name);
		priv->sink_index = info->index;
		priv->sink_volume = info->volume;
		priv->sink_mute = info->mute != 0;
		priv->have_sink = TRUE;
		priv->got_sink_in_scan = TRUE;
	}
}

static void
sink_info_cb (pa_context *ctx, const pa_sink_info *info, int eol, void *userdata)
{
	AcmeVolumePulse *self = ACME_VOLUME_PULSE (userdata);
	AcmeVolumePulsePrivate *priv = self->priv;

	if (eol > 0) {
		if (!priv->got_sink_in_scan) {
			finish_op (pa_context_get_sink_info_list (ctx, sink_list_cb, self));
			return;
		}
		priv->reading = FALSE;
		if (priv->read_again && !priv->pending_changes) {
			priv->read_again = FALSE;
			read_default_sink (self);
		}
		return;
	}
	if (eol < 0) {
		finish_op (pa_context_get_sink_info_list (ctx, sink_list_cb, self));
		return;
	}
	if (info == NULL)
		return;

	if (priv->pending_changes == 0) {
		priv->sink_index = info->index;
		priv->sink_volume = info->volume;
		priv->sink_mute = info->mute != 0;
		priv->have_sink = TRUE;
		priv->got_sink_in_scan = TRUE;
	}
}

static void
server_info_cb (pa_context *ctx, const pa_server_info *info, void *userdata)
{
	AcmeVolumePulse *self = ACME_VOLUME_PULSE (userdata);
	AcmeVolumePulsePrivate *priv = self->priv;

	priv->got_sink_in_scan = FALSE;
	if (info == NULL || info->default_sink_name == NULL ||
	    info->default_sink_name[0] == '\0' ||
	    strcmp (info->default_sink_name, "@DEFAULT_SINK@") == 0) {
		finish_op (pa_context_get_sink_info_list (ctx, sink_list_cb, self));
		return;
	}

	g_free (priv->default_sink_name);
	priv->default_sink_name = g_strdup (info->default_sink_name);
	finish_op (pa_context_get_sink_info_by_name (ctx, priv->default_sink_name, sink_info_cb, self));
}

static void
read_default_sink (AcmeVolumePulse *self)
{
	AcmeVolumePulsePrivate *priv = self->priv;

	if (priv->context == NULL || pa_context_get_state (priv->context) != PA_CONTEXT_READY)
		return;

	if (priv->reading || priv->pending_changes > 0) {
		priv->read_again = TRUE;
		return;
	}

	priv->reading = TRUE;
	priv->read_again = FALSE;
	finish_op (pa_context_get_server_info (priv->context, server_info_cb, self));
}

static void
subscribe_cb (pa_context *ctx, pa_subscription_event_type_t type, uint32_t idx, void *userdata)
{
	read_default_sink (ACME_VOLUME_PULSE (userdata));
}

static gboolean
reconnect_cb (gpointer userdata)
{
	AcmeVolumePulse *self = ACME_VOLUME_PULSE (userdata);

	self->priv->reconnect_id = 0;
	connect_to_server (self);
	return G_SOURCE_REMOVE;
}

static void
disconnect_from_server (AcmeVolumePulse *self)
{
	AcmeVolumePulsePrivate *priv = self->priv;

	if (priv->reconnect_id != 0) {
		g_source_remove (priv->reconnect_id);
		priv->reconnect_id = 0;
	}
	if (priv->context != NULL) {
		pa_context_set_state_callback (priv->context, NULL, NULL);
		pa_context_set_subscribe_callback (priv->context, NULL, NULL);
		pa_context_disconnect (priv->context);
		pa_context_unref (priv->context);
		priv->context = NULL;
	}
	g_clear_pointer (&priv->default_sink_name, g_free);
	priv->have_sink = FALSE;
	priv->reading = FALSE;
	priv->read_again = FALSE;
	priv->pending_changes = 0;
}

static void
state_cb (pa_context *ctx, void *userdata)
{
	AcmeVolumePulse *self = ACME_VOLUME_PULSE (userdata);
	AcmeVolumePulsePrivate *priv = self->priv;

	switch (pa_context_get_state (ctx)) {
	case PA_CONTEXT_READY:
		pa_context_set_subscribe_callback (ctx, subscribe_cb, self);
		finish_op (pa_context_subscribe (ctx,
						 PA_SUBSCRIPTION_MASK_SINK | PA_SUBSCRIPTION_MASK_SERVER,
						 NULL, NULL));
		read_default_sink (self);
		break;
	case PA_CONTEXT_FAILED:
	case PA_CONTEXT_TERMINATED:
		priv->have_sink = FALSE;
		if (priv->reconnect_id == 0)
			priv->reconnect_id = g_timeout_add_seconds (RECONNECT_SECONDS, reconnect_cb, self);
		break;
	default:
		break;
	}
}

static void
connect_to_server (AcmeVolumePulse *self)
{
	AcmeVolumePulsePrivate *priv = self->priv;

	disconnect_from_server (self);
	if (priv->loop == NULL)
		return;

	priv->context = pa_context_new (pa_glib_mainloop_get_api (priv->loop), "GNOME Settings Daemon");
	if (priv->context == NULL)
		return;

	pa_context_set_state_callback (priv->context, state_cb, self);
	if (pa_context_connect (priv->context, NULL, PA_CONTEXT_NOFAIL, NULL) < 0 &&
	    priv->reconnect_id == 0) {
		priv->reconnect_id = g_timeout_add_seconds (RECONNECT_SECONDS, reconnect_cb, self);
	}
}

static void
change_confirmed_cb (pa_context *ctx, int success, void *userdata)
{
	AcmeVolumePulse *self = ACME_VOLUME_PULSE (userdata);
	AcmeVolumePulsePrivate *priv = self->priv;

	if (priv->pending_changes > 0)
		priv->pending_changes--;
	if (priv->pending_changes == 0)
		read_default_sink (self);
}

static int
acme_volume_pulse_get_volume (AcmeVolume *vol)
{
	AcmeVolumePulse *self = ACME_VOLUME_PULSE (vol);
	AcmeVolumePulsePrivate *priv = self->priv;

	if (!priv->have_sink)
		return 0;

	return (int) (((guint64) pa_cvolume_max (&priv->sink_volume) * 100 + PA_VOLUME_NORM / 2) / PA_VOLUME_NORM);
}

static void
acme_volume_pulse_set_volume (AcmeVolume *vol, int val)
{
	AcmeVolumePulse *self = ACME_VOLUME_PULSE (vol);
	AcmeVolumePulsePrivate *priv = self->priv;
	pa_volume_t target;
	pa_operation *op;

	if (!priv->have_sink || priv->context == NULL ||
	    pa_context_get_state (priv->context) != PA_CONTEXT_READY)
		return;

	val = CLAMP (val, 0, 100);
	target = (pa_volume_t) (((guint64) val * PA_VOLUME_NORM + 50) / 100);

	/* pa_cvolume_scale keeps a zero volume at zero, so set all channels directly from 0. */
	if (pa_cvolume_max (&priv->sink_volume) == PA_VOLUME_MUTED)
		pa_cvolume_set (&priv->sink_volume, priv->sink_volume.channels, target);
	else
		pa_cvolume_scale (&priv->sink_volume, target);

	op = pa_context_set_sink_volume_by_index (priv->context, priv->sink_index,
						  &priv->sink_volume, change_confirmed_cb, self);
	if (op != NULL) {
		priv->pending_changes++;
		pa_operation_unref (op);
	}
}

static gboolean
acme_volume_pulse_get_mute (AcmeVolume *vol)
{
	AcmeVolumePulse *self = ACME_VOLUME_PULSE (vol);

	if (!self->priv->have_sink)
		return FALSE;

	return self->priv->sink_mute;
}

static void
acme_volume_pulse_set_mute (AcmeVolume *vol, gboolean val)
{
	AcmeVolumePulse *self = ACME_VOLUME_PULSE (vol);
	AcmeVolumePulsePrivate *priv = self->priv;
	pa_operation *op;

	if (!priv->have_sink || priv->context == NULL ||
	    pa_context_get_state (priv->context) != PA_CONTEXT_READY)
		return;

	priv->sink_mute = val != FALSE;
	op = pa_context_set_sink_mute_by_index (priv->context, priv->sink_index,
						priv->sink_mute ? 1 : 0, change_confirmed_cb, self);
	if (op != NULL) {
		priv->pending_changes++;
		pa_operation_unref (op);
	}
}

static void
acme_volume_pulse_finalize (GObject *object)
{
	AcmeVolumePulse *self = ACME_VOLUME_PULSE (object);

	if (self->priv != NULL) {
		disconnect_from_server (self);
		if (self->priv->loop != NULL) {
			pa_glib_mainloop_free (self->priv->loop);
			self->priv->loop = NULL;
		}
		g_free (self->priv);
		self->priv = NULL;
	}

	G_OBJECT_CLASS (acme_volume_pulse_parent_class)->finalize (object);
}

static void
acme_volume_pulse_init (AcmeVolumePulse *self)
{
	self->priv = g_new0 (AcmeVolumePulsePrivate, 1);
	self->priv->loop = pa_glib_mainloop_new (NULL);
	connect_to_server (self);
}

static void
acme_volume_pulse_class_init (AcmeVolumePulseClass *klass)
{
	AcmeVolumeClass *volume_class = ACME_VOLUME_CLASS (klass);
	GObjectClass *object_class = G_OBJECT_CLASS (klass);

	volume_class->get_volume = acme_volume_pulse_get_volume;
	volume_class->set_volume = acme_volume_pulse_set_volume;
	volume_class->get_mute = acme_volume_pulse_get_mute;
	volume_class->set_mute = acme_volume_pulse_set_mute;
	object_class->finalize = acme_volume_pulse_finalize;
}
