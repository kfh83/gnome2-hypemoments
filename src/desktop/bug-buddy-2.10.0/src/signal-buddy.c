#include "signal-buddy.h"

typedef struct _SignalSource SignalSource;
struct _SignalSource {
	GSource       source;

	BBSignalFunc  func;
	gint8         signal;
	guint8        index;
	guint8        shift;
};

static	guint32	signals_notified[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };

static gboolean
bb_signal_prepare (GSource  *source,
		    gint     *timeout)
{
	SignalSource *ss = (SignalSource *)source;

	return (signals_notified[ss->index] & (1U << ss->shift)) != 0;
}

static gboolean
bb_signal_check (GSource *source)
{
	SignalSource *ss = (SignalSource *)source;

	return (signals_notified[ss->index] & (1U << ss->shift)) != 0;
}

static gboolean
bb_signal_dispatch (GSource     *source,
		     GSourceFunc  callback,
		     gpointer     user_data)
{
	SignalSource *ss = (SignalSource *)source;

	signals_notified[ss->index] &= ~(1U << ss->shift);

	if (!ss->func)
		return FALSE;

	return ss->func (ss->signal, user_data);
}

static GSourceFuncs signal_funcs = {
	bb_signal_prepare,
	bb_signal_check,
	bb_signal_dispatch,
	NULL,
	NULL,
	NULL
};

guint
bb_signal_add (gint8	      signal,
		BBSignalFunc function,
		gpointer      data)
{
	return bb_signal_add_full (G_PRIORITY_DEFAULT, signal, function, data, NULL);
}

guint
bb_signal_add_full (gint           priority,
		     gint8          signal,
		     BBSignalFunc  function,
		     gpointer       data,
		     GDestroyNotify destroy)
{
	GSource *source;
	SignalSource *ss;
	guint s = 128 + signal;
	guint id;

	g_return_val_if_fail (function != NULL, 0);

	source = g_source_new (&signal_funcs, sizeof (SignalSource));
	ss = (SignalSource *)source;

	ss->func = function;
	ss->signal = signal;
	ss->index = s / 32;
	ss->shift = s % 32;

	g_source_set_priority (source, priority);
	g_source_set_callback (source, NULL, data, destroy);
	g_source_set_can_recurse (source, TRUE);

	id = g_source_attach (source, NULL);
	g_source_unref (source);

	return id;
}

void
bb_signal_notify (gint8 signal)
{
	guint index, shift;
	guint s = 128 + signal;

	index = s / 32;
	shift = s % 32;

	signals_notified[index] |= 1U << shift;
}
