#ifndef __GVA_MIXER_H__
#define __GVA_MIXER_H__

#include <glib-object.h>
#include <pulse/pulseaudio.h>

G_BEGIN_DECLS

typedef enum {
	MIXER_PLAYBACK,
	MIXER_RECORDING,
	MIXER_NUM_KINDS
} MixerKind;

/* A device that plays or records sound */
typedef struct {
	MixerKind kind;
	guint32 index;
	char *name; /* stays the same between sessions */
	char *label;
	pa_cvolume volume;
	gboolean mute;
} MixerDevice;

#define GVA_TYPE_MIXER (gva_mixer_get_type ())
G_DECLARE_FINAL_TYPE (GvaMixer, gva_mixer, GVA, MIXER, GObject)

/* Connects to the user's sound server in the background, and again whenever the server comes back. The signal
 * "changed" tells that the devices or their volumes may be different.
 */
GvaMixer *gva_mixer_new (void);

/* The devices of one kind, as MixerDevice. They belong to the mixer and are valid until its next "changed". */
const GList *gva_mixer_get_devices (GvaMixer *mixer, MixerKind kind);

/* The device with this name. A missing device, an empty name and NULL give the server's default device, and NULL comes
 * back when there is none.
 */
const MixerDevice *gva_mixer_get_device (GvaMixer *mixer, MixerKind kind, const char *name);

/* Volumes are percentages. The loudest channel of a device counts, and the balance between channels is kept. */
guint32 gva_mixer_get_volume (const MixerDevice *device);
void gva_mixer_set_volume (GvaMixer *mixer, const MixerDevice *device, guint32 volume);
void gva_mixer_set_mute (GvaMixer *mixer, const MixerDevice *device, gboolean mute);

G_END_DECLS

#endif /* __GVA_MIXER_H__ */
