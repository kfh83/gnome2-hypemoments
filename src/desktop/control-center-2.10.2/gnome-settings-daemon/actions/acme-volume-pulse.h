/* acme-volume-pulse.h - PulseAudio/PipeWire backend for AcmeVolume. */

#ifndef ACME_VOLUME_PULSE_H
#define ACME_VOLUME_PULSE_H

#include "acme-volume.h"

G_BEGIN_DECLS

#define ACME_TYPE_VOLUME_PULSE        (acme_volume_pulse_get_type ())
#define ACME_VOLUME_PULSE(obj)        (G_TYPE_CHECK_INSTANCE_CAST ((obj), ACME_TYPE_VOLUME_PULSE, AcmeVolumePulse))
#define ACME_IS_VOLUME_PULSE(obj)     (G_TYPE_CHECK_INSTANCE_TYPE ((obj), ACME_TYPE_VOLUME_PULSE))

typedef struct _AcmeVolumePulse AcmeVolumePulse;
typedef struct _AcmeVolumePulseClass AcmeVolumePulseClass;
typedef struct _AcmeVolumePulsePrivate AcmeVolumePulsePrivate;

struct _AcmeVolumePulse {
	AcmeVolume parent;
	AcmeVolumePulsePrivate *priv;
};

struct _AcmeVolumePulseClass {
	AcmeVolumeClass parent;
};

GType acme_volume_pulse_get_type (void);

G_END_DECLS

#endif /* ACME_VOLUME_PULSE_H */
