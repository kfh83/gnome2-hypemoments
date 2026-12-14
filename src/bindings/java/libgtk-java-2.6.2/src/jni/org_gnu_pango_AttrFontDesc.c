/*
 * Java-Gnome Bindings Library
 *
 * Copyright 1998-2004 the Java-Gnome Team, all rights reserved.
 *
 * The Java-Gnome bindings library is free software distributed under
 * the terms of the GNU Library General Public License version 2.
 */

#include <jni.h>
#include <pango/pango.h>
#include "jg_jnu.h"

#ifdef __cplusplus
extern "C" 
{
#endif


PangoFontDescription * PangoAttrFontDesc_get_desc (PangoAttrFontDesc * cptr) 
{
    return cptr->desc;
}

/*
 * Class:     org.gnu.pango.AttrFontDesc
 * Method:    getDesc
 * Signature: (I)I
 */
JNIEXPORT jobject JNICALL Java_org_gnu_pango_AttrFontDesc_getDesc (JNIEnv *env, jclass cls, jobject obj) 
{
    PangoAttrFontDesc *obj_g = (PangoAttrFontDesc *)getPointerFromHandle(env, obj);
    return getHandleFromPointer(env, PangoAttrFontDesc_get_desc (obj_g));
}


#ifdef __cplusplus
}

#endif
