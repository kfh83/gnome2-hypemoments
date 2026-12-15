#include <config.h>

#include <glib/gi18n.h>
#include <pulse/glib-mainloop.h>

#include "mixer.h"

#define RECONNECT_SECONDS 2

struct _GvaMixer {
	GObject parent;

	pa_glib_mainloop *loop;
	pa_context *context;
	guint32 reconnect_id;

	GList *devices[MIXER_NUM_KINDS];
	char *defaults[MIXER_NUM_KINDS];

	/* What the server is sending. It replaces the lists above when it is complete. */
	GList *incoming[MIXER_NUM_KINDS];
	char *incoming_defaults[MIXER_NUM_KINDS];
	gboolean reading;
	gboolean read_again;

	/* Changes that the server hasn't confirmed. Until it has, its answers may hold older volumes. */
	guint32 pending_changes;
};

enum {
	CHANGED,
	NUM_SIGNALS
};

static guint signals[NUM_SIGNALS];

static void read_server (GvaMixer *mixer);
static void connect_to_server (GvaMixer *mixer);

G_DEFINE_TYPE (GvaMixer, gva_mixer, G_TYPE_OBJECT)

static void
free_device (gpointer data)
{
	MixerDevice *device = data;

	g_free (device->name);
	g_free (device->label);
	g_free (device);
}

static void
clear_lists (GList **devices, char **defaults)
{
	for (gsize kind = 0; kind < MIXER_NUM_KINDS; kind++) {
		g_list_free_full (g_steal_pointer (&devices[kind]), free_device);
		g_clear_pointer (&defaults[kind], g_free);
	}
}

static void
add_device (GvaMixer *mixer, MixerKind kind, guint32 index, const char *name, const char *label,
            const pa_cvolume *volume, gboolean mute)
{
	MixerDevice *device = g_new (MixerDevice, 1);

	*device = (MixerDevice) { kind, index, g_strdup (name), g_strdup (label), *volume, mute };
	mixer->incoming[kind] = g_list_append (mixer->incoming[kind], device);
}

static void
server_received (pa_context *context, const pa_server_info *info, void *data)
{
	GvaMixer *mixer = data;

	if (!info)
		return;

	mixer->incoming_defaults[MIXER_PLAYBACK] = g_strdup (info->default_sink_name);
	mixer->incoming_defaults[MIXER_RECORDING] = g_strdup (info->default_source_name);
}

static void
sink_received (pa_context *context, const pa_sink_info *info, int end, void *data)
{
	if (!end)
		add_device (data, MIXER_PLAYBACK, info->index, info->name, info->description, &info->volume, info->mute != 0);
}

/* The last answer of a reading */
static void
source_received (pa_context *context, const pa_source_info *info, int end, void *data)
{
	GvaMixer *mixer = data;

	if (!end) {
		if (info->monitor_of_sink == PA_INVALID_INDEX)
			add_device (mixer, MIXER_RECORDING, info->index, info->name, info->description, &info->volume,
			            info->mute != 0);
		return;
	}

	mixer->reading = FALSE;

	if (!mixer->pending_changes && !mixer->read_again) {
		clear_lists (mixer->devices, mixer->defaults);
		for (gsize kind = 0; kind < MIXER_NUM_KINDS; kind++) {
			mixer->devices[kind] = g_steal_pointer (&mixer->incoming[kind]);
			mixer->defaults[kind] = g_steal_pointer (&mixer->incoming_defaults[kind]);
		}
		g_signal_emit (mixer, signals[CHANGED], 0);
	} else if (!mixer->pending_changes)
		read_server (mixer);
}

static void
finish (pa_operation *operation)
{
	if (operation)
		pa_operation_unref (operation);
}

static void
read_server (GvaMixer *mixer)
{
	/* A reading that already runs may miss the newest change. */
	mixer->read_again = mixer->reading;
	if (mixer->reading || mixer->pending_changes)
		return;

	mixer->reading = TRUE;
	clear_lists (mixer->incoming, mixer->incoming_defaults);
	finish (pa_context_get_server_info (mixer->context, server_received, mixer));
	finish (pa_context_get_sink_info_list (mixer->context, sink_received, mixer));
	finish (pa_context_get_source_info_list (mixer->context, source_received, mixer));
}

static void
server_changed (pa_context *context, pa_subscription_event_type_t event, uint32_t index, void *data)
{
	read_server (data);
}

static gboolean
reconnect (gpointer data)
{
	GvaMixer *mixer = data;

	mixer->reconnect_id = 0;
	connect_to_server (mixer);
	return G_SOURCE_REMOVE;
}

static void
disconnect_from_server (GvaMixer *mixer)
{
	if (mixer->reconnect_id)
		g_source_remove (mixer->reconnect_id);
	mixer->reconnect_id = 0;

	if (mixer->context) {
		pa_context_set_state_callback (mixer->context, NULL, NULL);
		pa_context_set_subscribe_callback (mixer->context, NULL, NULL);
		pa_context_disconnect (mixer->context);
		pa_context_unref (mixer->context);
	}
	mixer->context = NULL;

	mixer->reading = FALSE;
	mixer->read_again = FALSE;
	mixer->pending_changes = 0;
	clear_lists (mixer->incoming, mixer->incoming_defaults);
	clear_lists (mixer->devices, mixer->defaults);
}

static void
state_changed (pa_context *context, void *data)
{
	GvaMixer *mixer = data;

	switch (pa_context_get_state (context)) {
	case PA_CONTEXT_READY:
		pa_context_set_subscribe_callback (context, server_changed, mixer);
		finish (pa_context_subscribe (context, PA_SUBSCRIPTION_MASK_SINK | PA_SUBSCRIPTION_MASK_SOURCE
		                              | PA_SUBSCRIPTION_MASK_SERVER, NULL, NULL));
		read_server (mixer);
		break;
	case PA_CONTEXT_FAILED:
	case PA_CONTEXT_TERMINATED:
		/* The context is in use here, so it is replaced later. */
		if (!mixer->reconnect_id)
			mixer->reconnect_id = g_timeout_add_seconds (RECONNECT_SECONDS, reconnect, mixer);
		clear_lists (mixer->devices, mixer->defaults);
		g_signal_emit (mixer, signals[CHANGED], 0);
		break;
	default:
		break;
	}
}

static void
connect_to_server (GvaMixer *mixer)
{
	disconnect_from_server (mixer);

	mixer->context = pa_context_new (pa_glib_mainloop_get_api (mixer->loop), _("Volume Applet"));
	pa_context_set_state_callback (mixer->context, state_changed, mixer);
	if (pa_context_connect (mixer->context, NULL, PA_CONTEXT_NOFAIL, NULL) < 0 && !mixer->reconnect_id)
		mixer->reconnect_id = g_timeout_add_seconds (RECONNECT_SECONDS, reconnect, mixer);
}

static void
gva_mixer_init (GvaMixer *mixer)
{
	mixer->loop = pa_glib_mainloop_new (NULL);
	connect_to_server (mixer);
}

static void
gva_mixer_finalize (GObject *object)
{
	GvaMixer *mixer = GVA_MIXER (object);

	disconnect_from_server (mixer);
	pa_glib_mainloop_free (mixer->loop);
	G_OBJECT_CLASS (gva_mixer_parent_class)->finalize (object);
}

static void
gva_mixer_class_init (GvaMixerClass *klass)
{
	G_OBJECT_CLASS (klass)->finalize = gva_mixer_finalize;
	signals[CHANGED] = g_signal_new ("changed", G_TYPE_FROM_CLASS (klass), G_SIGNAL_RUN_LAST, 0, NULL, NULL, NULL,
	                                 G_TYPE_NONE, 0);
}

GvaMixer *
gva_mixer_new (void)
{
	return g_object_new (GVA_TYPE_MIXER, NULL);
}

const GList *
gva_mixer_get_devices (GvaMixer *mixer, MixerKind kind)
{
	return mixer->devices[kind];
}

static MixerDevice *
find_device (GvaMixer *mixer, MixerKind kind, const char *name)
{
	for (GList *item = mixer->devices[kind]; item; item = item->next) {
		MixerDevice *device = item->data;

		if (g_strcmp0 (device->name, name) == 0)
			return device;
	}

	return NULL;
}

const MixerDevice *
gva_mixer_get_device (GvaMixer *mixer, MixerKind kind, const char *name)
{
	const MixerDevice *device = find_device (mixer, kind, name);

	if (!device)
		device = find_device (mixer, kind, mixer->defaults[kind]);
	if (!device && mixer->devices[kind])
		device = mixer->devices[kind]->data;
	return device;
}

guint32
gva_mixer_get_volume (const MixerDevice *device)
{
	return (pa_cvolume_max (&device->volume) * 100 + PA_VOLUME_NORM / 2) / PA_VOLUME_NORM;
}

static void
change_confirmed (pa_context *context, int success, void *data)
{
	GvaMixer *mixer = data;

	mixer->pending_changes--;
	if (!mixer->pending_changes)
		read_server (mixer);
}

static void
change_sent (GvaMixer *mixer, pa_operation *operation)
{
	if (operation)
		mixer->pending_changes++;
	finish (operation);
	g_signal_emit (mixer, signals[CHANGED], 0);
}

void
gva_mixer_set_volume (GvaMixer *mixer, const MixerDevice *device, guint32 volume)
{
	MixerDevice *own = find_device (mixer, device->kind, device->name);

	g_return_if_fail (own != NULL);

	pa_cvolume_scale (&own->volume, (pa_volume_t) ((guint64) MIN (volume, 100) * PA_VOLUME_NORM / 100));
	change_sent (mixer, (own->kind == MIXER_PLAYBACK ? pa_context_set_sink_volume_by_index
	                                                 : pa_context_set_source_volume_by_index)
	                    (mixer->context, own->index, &own->volume, change_confirmed, mixer));
}

void
gva_mixer_set_mute (GvaMixer *mixer, const MixerDevice *device, gboolean mute)
{
	MixerDevice *own = find_device (mixer, device->kind, device->name);

	g_return_if_fail (own != NULL);

	own->mute = mute;
	change_sent (mixer, (own->kind == MIXER_PLAYBACK ? pa_context_set_sink_mute_by_index
	                                                 : pa_context_set_source_mute_by_index)
	                    (mixer->context, own->index, mute, change_confirmed, mixer));
}
