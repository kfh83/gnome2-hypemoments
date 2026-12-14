#ifndef __GST_SPC_H__
#define __GST_SPC_H__

#include <gst/gst.h>

#include "spc.h"

G_BEGIN_DECLS

#define GST_TYPE_SPC \
  (gst_spc_get_type())
#define GST_SPC(obj) \
  (G_TYPE_CHECK_INSTANCE_CAST((obj),GST_TYPE_SPC,GstSpc))
#define GST_SPC_CLASS(klass) \
  (G_TYPE_CHECK_CLASS_CAST((klass),GST_TYPE_SPC,GstSpc))
#define GST_IS_SPC(obj) \
  (G_TYPE_CHECK_INSTANCE_TYPE((obj),GST_TYPE_SPC))
#define GST_IS_SPC_CLASS(klass) \
  (G_TYPE_CHECK_CLASS_TYPE((klass),GST_TYPE_SPC))

typedef struct _GstSpc GstSpc;
typedef struct _GstSpcClass GstSpcClass;
typedef struct _SPCInfo SPCInfo;

GType gst_spc_get_type (void);

G_END_DECLS

#endif /* __GST_SPC_H__ */
