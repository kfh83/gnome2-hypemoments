/* bacon-resize.c
 * Copyright (C) 2003-2004, Bastien Nocera <hadess@hadess.net>
 * All rights reserved.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place - Suite 330, Cambridge, MA 02139, USA.
 */

#include "config.h"
#include "bacon-resize.h"

#ifdef HAVE_XVIDMODE
#include <glib.h>
#include <gdk/gdkx.h>
#include <gdk/gdk.h>
#include <X11/X.h>
#include <X11/Xlib.h>
#include <X11/Xproto.h>

#include <X11/extensions/xf86vmode.h>
#include <X11/extensions/Xrandr.h>
#include <X11/extensions/Xrender.h>

/* XVidMode */
static XF86VidModeModeInfo **modelines = NULL;

/* XRandR */
static XRRScreenConfiguration *xr_screen_conf = NULL;
static Rotation xr_current_rotation;
static SizeID xr_original_size;
#endif

gboolean
bacon_resize_init (void)
{
	/* Disabled upstream: https://bugs.freedesktop.org/show_bug.cgi?id=1976 */
	return FALSE;
}

void
bacon_resize (void)
{
#ifdef HAVE_XVIDMODE
	int width, height, i, xr_nsize;
	XRRScreenSize *xr_sizes;
	gboolean found = FALSE;

	if (modelines == NULL || xr_screen_conf == NULL)
		return;

	XLockDisplay (GDK_DISPLAY());

	/* Check if there's a viewport */
	width = gdk_screen_width ();
	height = gdk_screen_height ();
	if (width == modelines[0]->hdisplay
			&& height == modelines[0]->vdisplay) {
		XUnlockDisplay (GDK_DISPLAY());
		return;
	}

	/* Find the xrandr mode that corresponds to the real size */
	xr_sizes = XRRConfigSizes (xr_screen_conf, &xr_nsize);
	xr_original_size = XRRConfigCurrentConfiguration
		(xr_screen_conf, &xr_current_rotation);

	for (i = 0; i < xr_nsize; i++) {
		if (modelines[0]->hdisplay == xr_sizes[i].width
		&& modelines[0]->vdisplay == xr_sizes[i].height) {
			found = TRUE;
			break;
		}
	}

	if (!found) {
		XUnlockDisplay (GDK_DISPLAY());
		return;
	}

	XRRSetScreenConfig (GDK_DISPLAY(),
			xr_screen_conf,
			GDK_ROOT_WINDOW(),
			(SizeID) i,
			xr_current_rotation,
			CurrentTime);

	XUnlockDisplay (GDK_DISPLAY());
#endif /* HAVE_XVIDMODE */
}

void
bacon_restore (void)
{
#ifdef HAVE_XVIDMODE
	if (xr_screen_conf == NULL)
		return;

	XLockDisplay (GDK_DISPLAY());
	XRRSetScreenConfig (GDK_DISPLAY(),
			xr_screen_conf,
			GDK_ROOT_WINDOW(),
			xr_original_size,
			xr_current_rotation,
			CurrentTime);
	XUnlockDisplay (GDK_DISPLAY());
#endif
}

