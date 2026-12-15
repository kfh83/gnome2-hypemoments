#ifndef FTSTREAM_VFS_H
#define FTSTREAM_VFS_H

#include <ft2build.h>
#include FT_FREETYPE_H
#include <glib.h>

FT_Error FT_New_Face_From_URI (FT_Library   library,
                               const gchar *uri,
                               FT_Long      face_index,
                               FT_Face     *aface);

#endif /* FTSTREAM_VFS_H */
