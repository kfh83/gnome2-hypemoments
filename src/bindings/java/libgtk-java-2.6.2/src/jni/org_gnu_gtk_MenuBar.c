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
 * Class:     org.gnu.gtk.MenuBar
 * Method:    gtk_menu_bar_get_type
 */
JNIEXPORT jint JNICALL Java_org_gnu_gtk_MenuBar_gtk_1menu_1bar_1get_1type (JNIEnv *env, jclass 
    cls) 
{
    return (jint)gtk_menu_bar_get_type ();
}

/*
 * Class:     org.gnu.gtk.MenuBar
 * Method:    gtk_menu_bar_new
 */
JNIEXPORT jobject JNICALL Java_org_gnu_gtk_MenuBar_gtk_1menu_1bar_1new (JNIEnv *env, jclass cls) 
{
    return getHandleFromPointer(env, gtk_menu_bar_new ());
}


#ifdef __cplusplus
}

#endif
