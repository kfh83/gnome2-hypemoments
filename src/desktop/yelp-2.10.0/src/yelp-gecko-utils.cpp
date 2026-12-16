/* -*- Mode: C; tab-width: 8; indent-tabs-mode: t; c-basic-offset: 8 -*- */
/*
 * Copyright (C) 2004 Marco Pesenti Gritti
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License as
 * published by the Free Software Foundation; either version 2 of the
 * License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public
 * License along with this program; if not, write to the
 * Free Software Foundation, Inc., 59 Temple Place - Suite 330,
 * Boston, MA 02111-1307, USA.
 *
 * Author: Marco Pesenti Gritti <marco@gnome.org>
 */

#include "config.h"

#include <gtk/gtk.h>
#include <gtkmozembed.h>
#include <gtkmozembed_internal.h>
#include <nsIWebBrowser.h>
#include <nsIWebBrowserFind.h>
#include <nsIWebBrowserFocus.h>
#include <nsIClipboardCommands.h>
#include <nsICommandManager.h>
#include <nsCOMPtr.h>
#include <nsIInterfaceRequestorUtils.h>
#include <nsReadableUtils.h>
#include <nsString.h>
#include <nsIPrefService.h>
#include <nsIServiceManager.h>
#include <nsIDOMMouseEvent.h>
#include <nsIDOMNSEvent.h>
#include <nsIDOMEventTarget.h>
#include <nsIDOMNode.h>
#include <nsIDOMElement.h>
#include <nsIDOMDocument.h>
#include <nsIDOMHTMLDocument.h>
#include <nsIDOMHTMLCollection.h>
#include <nsIDOMHTMLAnchorElement.h>
#include <nsIDOMNSHTMLElement.h>
#include <nsIDOMWindow.h>
#include <stdlib.h>

#include "yelp-gecko-utils.h"

static gboolean
yelp_util_split_font_string (const gchar *font_name, gchar **name, gint *size)
{
	gchar *tmp_name, *ch;
	
	if (!font_name)
		return FALSE;

	tmp_name = g_strdup (font_name);

	ch = g_utf8_strrchr (tmp_name, -1, ' ');
	if (!ch || ch == tmp_name) {
		g_free (tmp_name);
		return FALSE;
	}

	*ch = '\0';

	*name = tmp_name;
	*size = (gint) strtol (ch + 1, (char **) NULL, 10);
	
	return TRUE;
}

static gboolean
gecko_prefs_set_bool (const gchar *key, gboolean value)
{
	nsCOMPtr<nsIPrefService> prefService =
		do_GetService (NS_PREFSERVICE_CONTRACTID);
	if (!prefService)
		return FALSE;

	nsCOMPtr<nsIPrefBranch> pref;
	prefService->GetBranch ("", getter_AddRefs (pref));

	if (pref) {
		nsresult rv = pref->SetBoolPref (key, value);
		return NS_SUCCEEDED (rv) ? TRUE : FALSE;
	}
	
	return FALSE;
}

static gboolean
gecko_prefs_set_string (const gchar *key, const gchar *value)
{
	if (!value)
		return FALSE;

	nsCOMPtr<nsIPrefService> prefService =
		do_GetService (NS_PREFSERVICE_CONTRACTID);
	if (!prefService)
		return FALSE;

	nsCOMPtr<nsIPrefBranch> pref;
	prefService->GetBranch ("", getter_AddRefs (pref));

	if (pref) {
		nsresult rv = pref->SetCharPref (key, value);
		return NS_SUCCEEDED (rv) ? TRUE : FALSE;
	}
	
	return FALSE;
}

static gboolean
gecko_prefs_set_int (const gchar *key, gint value)
{
	nsCOMPtr<nsIPrefService> prefService =
		do_GetService (NS_PREFSERVICE_CONTRACTID);
	if (!prefService)
		return FALSE;

	nsCOMPtr<nsIPrefBranch> pref;
	prefService->GetBranch ("", getter_AddRefs (pref));

	if (pref) {
		nsresult rv = pref->SetIntPref (key, value);
		return NS_SUCCEEDED (rv) ? TRUE : FALSE;
	}
	
	return FALSE;
}

extern "C" void
yelp_gecko_set_caret (gboolean value)
{
	gecko_prefs_set_bool ("accessibility.browsewithcaret", value);
}

extern "C" void
yelp_gecko_set_color (YelpColorType type, const gchar *color)
{
	gecko_prefs_set_bool ("browser.display.use_system_colors", FALSE);
	switch (type) {
	case YELP_COLOR_TEXT:
		gecko_prefs_set_string ("browser.display.foreground_color",
					color);
		break;
	case YELP_COLOR_ANCHOR:
		gecko_prefs_set_string ("browser.anchor_color",
					color);
		break;
	case YELP_COLOR_BACKGROUND:
		gecko_prefs_set_string ("browser.display.background_color",
					color);
		break;
	default:
		break;
	}
}

extern "C" void
yelp_gecko_set_font (YelpFontType font_type, const gchar *fontname)
{
	gchar *name;
	gint   size;

	name = NULL;
	if (!yelp_util_split_font_string (fontname, &name, &size)) {
		return;
	}

	gecko_prefs_set_string ("font.size.unit", "pt");

	switch (font_type) {
	case YELP_FONT_VARIABLE:
		gecko_prefs_set_string ("font.name.variable.x-western", 
					name);
		gecko_prefs_set_int ("font.size.variable.x-western", 
				     size);
		break;
	case YELP_FONT_FIXED:
		gecko_prefs_set_string ("font.name.monospace.x-western", 
					name);
		gecko_prefs_set_int ("font.size.monospace.x-western", 
				     size);
		gecko_prefs_set_string ("font.name.fixed.x-western", 
					name);
		gecko_prefs_set_int ("font.size.fixed.x-western", 
				     size);
		break;
	default:
		break;
	}

	g_free (name);
}		   

extern "C" gboolean
yelp_gecko_find (GtkMozEmbed  *embed,
		 const gchar  *str,
		 gboolean      match_case,
		 gboolean      wrap,
		 gboolean      forward)
{
    PRBool didFind = PR_FALSE;

    g_return_val_if_fail (embed != NULL, FALSE);
    g_return_val_if_fail (str != NULL, FALSE);

    nsCOMPtr<nsIWebBrowser> webBrowser;
    gtk_moz_embed_get_nsIWebBrowser (embed, getter_AddRefs(webBrowser));
    if (!webBrowser)
	return FALSE;

    nsCOMPtr<nsIWebBrowserFind> finder (do_GetInterface(webBrowser));
    if (!finder)
	return FALSE;

    NS_ConvertUTF8toUTF16 ustr (str);

    finder->SetFindBackwards (!forward);
    finder->SetSearchString (ustr.get ());
    finder->SetMatchCase (match_case);
    finder->SetWrapFind (wrap);

    finder->FindNext (&didFind);

    return didFind ? TRUE : FALSE;
}

extern "C" gboolean
yelp_gecko_copy_selection (GtkMozEmbed *embed)
{
	g_return_val_if_fail (embed != NULL, FALSE);

	nsCOMPtr<nsIWebBrowser> webBrowser;
	gtk_moz_embed_get_nsIWebBrowser (embed, getter_AddRefs(webBrowser));
	if (!webBrowser)
		return FALSE;

	nsCOMPtr<nsIWebBrowserFocus> focus (do_QueryInterface (webBrowser));
	if (focus)
		focus->Activate ();

	nsCOMPtr<nsIClipboardCommands> clip (do_GetInterface(webBrowser));
	if (!clip)
		return FALSE;
	
	return NS_SUCCEEDED (clip->CopySelection ()) ? TRUE : FALSE;
}

extern "C" gboolean
yelp_gecko_select_all (GtkMozEmbed *embed)
{
	g_return_val_if_fail (embed != NULL, FALSE);

	nsCOMPtr<nsIWebBrowser> webBrowser;
	gtk_moz_embed_get_nsIWebBrowser (embed, getter_AddRefs(webBrowser));
	if (!webBrowser)
		return FALSE;

	nsCOMPtr<nsIWebBrowserFocus> focus (do_QueryInterface (webBrowser));
	if (focus)
		focus->Activate ();

	nsCOMPtr<nsIClipboardCommands> clip (do_GetInterface (webBrowser));
	if (!clip)
		return FALSE;

	return NS_SUCCEEDED (clip->SelectAll ()) ? TRUE : FALSE;
}

extern "C" gboolean
yelp_gecko_jump_to_anchor (GtkMozEmbed *embed, const gchar *anchor)
{
	g_return_val_if_fail (embed != NULL, FALSE);
	if (!anchor || *anchor == '\0')
		return FALSE;

	nsCOMPtr<nsIWebBrowser> webBrowser;
	gtk_moz_embed_get_nsIWebBrowser (embed, getter_AddRefs (webBrowser));
	if (!webBrowser)
		return FALSE;

	nsCOMPtr<nsIDOMWindow> domWindow;
	webBrowser->GetContentDOMWindow (getter_AddRefs (domWindow));
	if (!domWindow)
		return FALSE;

	nsCOMPtr<nsIDOMDocument> domDoc;
	domWindow->GetDocument (getter_AddRefs (domDoc));
	if (!domDoc)
		return FALSE;

	NS_ConvertUTF8toUTF16 target (anchor);
	nsCOMPtr<nsIDOMElement> elem;
	domDoc->GetElementById (target, getter_AddRefs (elem));

	nsCOMPtr<nsIDOMNode> targetNode (do_QueryInterface (elem));

	if (!targetNode) {
		nsCOMPtr<nsIDOMHTMLDocument> htmlDoc (do_QueryInterface (domDoc));
		if (htmlDoc) {
			nsCOMPtr<nsIDOMHTMLCollection> anchors;
			htmlDoc->GetAnchors (getter_AddRefs (anchors));
			if (anchors) {
				PRUint32 len = 0;
				anchors->GetLength (&len);
				for (PRUint32 i = 0; i < len; i++) {
					nsCOMPtr<nsIDOMNode> item;
					anchors->Item (i, getter_AddRefs (item));
					nsCOMPtr<nsIDOMHTMLAnchorElement> a (do_QueryInterface (item));
					if (a) {
						nsAutoString name;
						a->GetName (name);
						if (name.Equals (target)) {
							targetNode = item;
							break;
						}
					}
				}
			}
		}
	}

	if (!targetNode)
		return FALSE;

	nsCOMPtr<nsIDOMNSHTMLElement> nsElem (do_QueryInterface (targetNode));
	if (!nsElem)
		return FALSE;

	return NS_SUCCEEDED (nsElem->ScrollIntoView (PR_TRUE)) ? TRUE : FALSE;
}

extern "C" gchar*
yelp_gecko_mouse_event (GtkMozEmbed  *html, gpointer dom_event)
{
	PRUint16 buttonCode = 0;

	g_return_val_if_fail (dom_event != NULL, NULL);

	nsCOMPtr<nsIDOMMouseEvent> event (do_QueryInterface 
					  ((nsIDOMEvent*) dom_event)); 

	if (!event) {
		return NULL;
	}

	event->GetButton (&buttonCode);

	if (buttonCode == 2) { 
		/* Mozilla uses 2 as its right mouse button code */
		nsresult result;

		nsCOMPtr<nsIDOMNSEvent> nsEvent = 
			do_QueryInterface (event, &result);

		if (NS_FAILED (result) || !nsEvent) 
			return NULL;
		
		nsCOMPtr<nsIDOMEventTarget> OriginalTarget;
		result = nsEvent->GetOriginalTarget (getter_AddRefs (OriginalTarget));
		if (NS_FAILED (result) || !OriginalTarget) 
			return NULL;
		
		nsCOMPtr<nsIDOMNode> node (do_QueryInterface (OriginalTarget));
		while (node) {
			nsCOMPtr<nsIDOMHTMLAnchorElement> anchor (do_QueryInterface (node));
			if (anchor) {
				nsAutoString href;
				if (NS_SUCCEEDED (anchor->GetHref (href)) && !href.IsEmpty ()) {
					NS_ConvertUTF16toUTF8 utf8 (href);
					return g_strdup (utf8.get ());
				}
			}
			nsCOMPtr<nsIDOMNode> parent;
			node->GetParentNode (getter_AddRefs (parent));
			node = parent;
		}
	}
	return NULL;
}

extern "C" gint
yelp_gecko_get_scroll_y (GtkMozEmbed *embed)
{
	PRInt32 scrollY = 0;

	g_return_val_if_fail (embed != NULL, 0);

	nsCOMPtr<nsIWebBrowser> webBrowser;
	gtk_moz_embed_get_nsIWebBrowser (embed, getter_AddRefs (webBrowser));
	if (!webBrowser)
		return 0;

	nsCOMPtr<nsIDOMWindow> domWindow;
	webBrowser->GetContentDOMWindow (getter_AddRefs (domWindow));
	if (!domWindow)
		return 0;

	domWindow->GetScrollY (&scrollY);
	return (gint) scrollY;
}

extern "C" gboolean
yelp_gecko_get_caret (void)
{
	nsCOMPtr<nsIPrefService> prefService =
		do_GetService (NS_PREFSERVICE_CONTRACTID);
	if (!prefService)
		return FALSE;

	nsCOMPtr<nsIPrefBranch> pref;
	prefService->GetBranch ("", getter_AddRefs (pref));
	if (!pref)
		return FALSE;

	PRBool value = PR_FALSE;
	if (NS_FAILED (pref->GetBoolPref ("accessibility.browsewithcaret", &value)))
		return FALSE;

	return value ? TRUE : FALSE;
}

extern "C" gint
yelp_gecko_get_font_size (YelpFontType font_type)
{
	nsCOMPtr<nsIPrefService> prefService =
		do_GetService (NS_PREFSERVICE_CONTRACTID);
	if (!prefService)
		return 0;

	nsCOMPtr<nsIPrefBranch> pref;
	prefService->GetBranch ("", getter_AddRefs (pref));
	if (!pref)
		return 0;

	const char *key = (font_type == YELP_FONT_FIXED)
		? "font.size.fixed.x-western"
		: "font.size.variable.x-western";
	PRInt32 size = 0;
	if (NS_FAILED (pref->GetIntPref (key, &size)))
		return 0;

	return (gint) size;
}
