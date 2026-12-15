/*
 * When including goo and glib headers in one file:
 *
 * #include "GList.h"
 * #include "gpdf-g-switch.h"
 * #include "glib.h"
 * < more glib/gtk+/gnome headers >
 * #include "gpdf-g-switch.h"
 */

#ifdef GPDF_GOO
#  undef GString
#  undef GList
#  undef GDir
#  undef GMutex
#  undef GPDF_GOO
#else
#  ifndef GPDF_G_SWITCH_TYPES_DEFINED
#    define GPDF_G_SWITCH_TYPES_DEFINED
typedef struct _GString G_String;
typedef struct _GList   G_List;
typedef struct _GDir    G_Dir;
typedef union  _GMutex  G_Mutex;
#  endif
#  define GString G_String
#  define GList   G_List
#  define GDir    G_Dir
#  define GMutex  G_Mutex
#  define GPDF_GOO
#endif
