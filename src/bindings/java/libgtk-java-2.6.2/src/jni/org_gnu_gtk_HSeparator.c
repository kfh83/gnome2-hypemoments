/*
 * Java-Gnome Bindings Library
 *
 * Copyright 1998-2004 the Java-Gnome Team, all rights reserved.
 *
 * The Java-Gnome bindings library is free software distributed under
 * the terms of the GNU Library General Public License version 2.
 */

#include <jni.h>
#include <gtk/gtk.h>
#include "jg_jnu.h"

#ifdef __cplusplus
extern "C" 
{
#endif

/*
 * Class:     org.gnu.gtk.HSeparator
 * Method:    gtk_hseparator_get_type
 */
JNIEXPORT jint JNICALL Java_org_gnu_gtk_HSeparator_gtk_1hseparator_1get_1type (JNIEnv *env, 
    jclass cls) 
{
    return (jint)gtk_hseparator_get_type ();
}

/*
 * Class:     org.gnu.gtk.HSeparator
 * Method:    gtk_hseparator_new
 */
JNIEXPORT jobject JNICALL Java_org_gnu_gtk_HSeparator_gtk_1hseparator_1new (JNIEnv *env, jclass 
    cls) 
{
    return getHandleFromPointer(env, gtk_hseparator_new ());
}

#ifdef __cplusplus
}

#endif
