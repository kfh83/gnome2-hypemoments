#ifndef GIOP_ENDIAN_H
#define GIOP_ENDIAN_H 1

#include <orbit/GIOP/giop-types.h>

G_BEGIN_DECLS

#ifdef ORBIT2_INTERNAL_API

void giop_byteswap(guchar *outdata,
		   const guchar *data,
		   gulong datalen);

#endif /* ORBIT2_INTERNAL_API */

G_END_DECLS

#endif
