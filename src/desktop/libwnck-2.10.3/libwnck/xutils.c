/* Xlib utils */

/*
 * Copyright (C) 2001 Havoc Pennington
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library; if not, write to the
 * Free Software Foundation, Inc., 59 Temple Place - Suite 330,
 * Boston, MA 02111-1307, USA.
 */

#include <config.h>
#include "xutils.h"
#include <string.h>
#include <stdio.h>
#include <gtk/gtk.h>
#include "screen.h"
#include "window.h"
#include "private.h"

/* Reads a property. Returns FALSE if the window doesn't have it with this type and format. Free the data with XFree.
 * Items of format 32 are longs, whatever the size of a long.
 */
static gboolean
get_property (Window   xwindow,
              Atom     atom,
              Atom     type,
              int      format,
              guchar **data,
              gulong  *n_items)
{
  Atom actual_type;
  int actual_format;
  gulong bytes_after;
  int err, result;

  *data = NULL;
  *n_items = 0;

  _wnck_error_trap_push ();
  actual_type = None;
  result = XGetWindowProperty (gdk_display,
                               xwindow,
                               atom,
                               0, G_MAXLONG,
                               False, type, &actual_type, &actual_format, n_items,
                               &bytes_after, data);
  err = _wnck_error_trap_pop ();
  if (err != Success ||
      result != Success)
    return FALSE;

  if (actual_type != type ||
      actual_format != format)
    {
      if (*data)
        XFree (*data);
      *data = NULL;
      return FALSE;
    }

  return TRUE;
}

/* Reads the first item of a property of format 32. */
static gboolean
get_first_item (Window  xwindow,
                Atom    atom,
                Atom    type,
                gulong *val)
{
  guchar *data;
  gulong n_items;

  *val = 0;

  if (!get_property (xwindow, atom, type, 32, &data, &n_items))
    return FALSE;

  if (n_items > 0)
    *val = *(gulong *) data;

  XFree (data);

  return n_items > 0;
}

/* Reads all items of a property of format 32. Free them with g_free. */
static gboolean
get_items (Window   xwindow,
           Atom     atom,
           Atom     type,
           gulong **items,
           int     *len)
{
  guchar *data;
  gulong n_items;

  *items = NULL;
  *len = 0;

  if (!get_property (xwindow, atom, type, 32, &data, &n_items))
    return FALSE;

  *items = g_memdup2 (data, n_items * sizeof (gulong));
  *len = n_items;

  XFree (data);

  return TRUE;
}

gboolean
_wnck_get_cardinal (Window  xwindow,
                    Atom    atom,
                    int    *val)
{
  gulong item;
  gboolean found;

  found = get_first_item (xwindow, atom, XA_CARDINAL, &item);
  *val = item;

  return found;
}

int
_wnck_get_wm_state (Window  xwindow)
{
  Atom wm_state;
  gulong item;

  wm_state = _wnck_atom_get ("WM_STATE");

  return get_first_item (xwindow, wm_state, wm_state, &item) ? (int) item : NormalState;
}

gboolean
_wnck_get_window (Window  xwindow,
                  Atom    atom,
                  Window *val)
{
  return get_first_item (xwindow, atom, XA_WINDOW, val);
}

gboolean
_wnck_get_pixmap (Window  xwindow,
                  Atom    atom,
                  Pixmap *val)
{
  return get_first_item (xwindow, atom, XA_PIXMAP, val);
}

static char*
text_property_to_utf8 (const XTextProperty *prop)
{
  char **list;
  int count;
  char *retval;
  
  list = NULL;

  count = gdk_text_property_to_utf8_list (gdk_x11_xatom_to_atom (prop->encoding),
                                          prop->format,
                                          prop->value,
                                          prop->nitems,
                                          &list);

  if (count == 0)
    return NULL;

  retval = list[0];
  list[0] = g_strdup (""); /* something to free */
  
  g_strfreev (list);

  return retval;
}

char*
_wnck_get_text_property (Window  xwindow,
                         Atom    atom)
{
  XTextProperty text;
  char *retval;
  
  _wnck_error_trap_push ();

  text.value = NULL;
  text.nitems = 0;
  if (XGetTextProperty (gdk_display,
                        xwindow,
                        &text,
                        atom))
    {
      retval = text_property_to_utf8 (&text);

      if (text.value)
        XFree (text.value);
    }
  else
    {
      retval = NULL;
    }
  
  _wnck_error_trap_pop ();

  return retval;
}

static char*
get_string_property_latin1 (Window  xwindow,
                            Atom    atom)
{
  guchar *str;
  gulong n_items;
  char *retval;

  if (!get_property (xwindow, atom, XA_STRING, 8, &str, &n_items))
    return NULL;

  retval = g_strdup ((char *) str);

  XFree (str);

  return retval;
}

char*
_wnck_get_utf8_property (Window  xwindow,
                         Atom    atom)
{
  guchar *val;
  gulong n_items;
  char *retval;

  if (!get_property (xwindow, atom, _wnck_atom_get ("UTF8_STRING"), 8, &val, &n_items))
    return NULL;

  retval = NULL;
  if (n_items > 0)
    {
      if (g_utf8_validate ((char *) val, n_items, NULL))
        retval = g_strndup ((char *) val, n_items);
      else
        g_warning ("Property %s contained invalid UTF-8\n",
                   _wnck_atom_name (atom));
    }

  XFree (val);

  return retval;
}

gboolean
_wnck_get_window_list (Window   xwindow,
                       Atom     atom,
                       Window **windows,
                       int     *len)
{
  return get_items (xwindow, atom, XA_WINDOW, windows, len);
}

gboolean
_wnck_get_atom_list (Window   xwindow,
                     Atom     atom,
                     Atom   **atoms,
                     int     *len)
{
  return get_items (xwindow, atom, XA_ATOM, atoms, len);
}

gboolean
_wnck_get_cardinal_list (Window   xwindow,
                         Atom     atom,
                         gulong **cardinals,
                         int     *len)
{
  return get_items (xwindow, atom, XA_CARDINAL, cardinals, len);
}

char**
_wnck_get_utf8_list (Window   xwindow,
                     Atom     atom)
{
  guchar *data;
  gulong nitems;
  char *val;
  char **retval;
  gulong i;
  int n_strings;
  int n;
  char *p;

  if (!get_property (xwindow, atom, _wnck_atom_get ("UTF8_STRING"), 8, &data, &nitems))
    return NULL;

  val = (char *) data;

  if (nitems == 0)
    {
      XFree (val);
      return NULL;
    }

  /* The strings are separated by nul. The last one may lack it. */
  n_strings = 0;
  for (i = 0; i < nitems; i++)
    if (val[i] == '\0')
      n_strings++;

  if (val[nitems - 1] != '\0')
    n_strings++;

  /* we're guaranteed that val has a nul on the end
   * by XGetWindowProperty
   */

  retval = g_new0 (char*, n_strings + 1);

  p = val;
  for (n = 0; n < n_strings; n++)
    {
      if (!g_utf8_validate (p, -1, NULL))
        {
          g_warning ("Property %s contained invalid UTF-8\n",
                     _wnck_atom_name (atom));
          XFree (val);
          g_strfreev (retval);
          return NULL;
        }

      retval[n] = g_strdup (p);

      p = p + strlen (p) + 1;
    }

  XFree (val);

  return retval;
}

void
_wnck_set_utf8_list (Window   xwindow,
                     Atom     atom,
                     char   **list)
{
  Atom utf8_string;
  GString *flattened;
  int i;
  
  utf8_string = _wnck_atom_get ("UTF8_STRING");  

  /* flatten to nul-separated list */
  flattened = g_string_new ("");
  i = 0;
  while (list[i] != NULL)
    {
      g_string_append_len (flattened, list[i],
                           strlen (list[i]) + 1);
      ++i;
    }

  _wnck_error_trap_push ();
  
  XChangeProperty (gdk_display,
		   xwindow,
                   atom,
		   utf8_string, 8, PropModeReplace,
		   (guchar *) flattened->str, flattened->len);
  
  _wnck_error_trap_pop ();

  g_string_free (flattened, TRUE);
}

void
_wnck_error_trap_push (void)
{
  gdk_error_trap_push ();
}

int
_wnck_error_trap_pop (void)
{
  XSync (gdk_display, False);
  return gdk_error_trap_pop ();
}

static GHashTable *atom_hash = NULL;
static GHashTable *reverse_atom_hash = NULL;

Atom
_wnck_atom_get (const char *atom_name)
{
  Atom retval;
  
  g_return_val_if_fail (atom_name != NULL, None);

  if (!atom_hash)
    {
      atom_hash = g_hash_table_new (g_str_hash, g_str_equal);
      reverse_atom_hash = g_hash_table_new (NULL, NULL);
    }
      
  retval = GPOINTER_TO_UINT (g_hash_table_lookup (atom_hash, atom_name));
  if (!retval)
    {
      retval = XInternAtom (gdk_display, atom_name, FALSE);

      if (retval != None)
        {
          char *name_copy;

          name_copy = g_strdup (atom_name);
          
          g_hash_table_insert (atom_hash,
                               name_copy,
                               GUINT_TO_POINTER (retval));
          g_hash_table_insert (reverse_atom_hash,
                               GUINT_TO_POINTER (retval),
                               name_copy);
        }
    }

  return retval;
}

const char*
_wnck_atom_name (Atom atom)
{
  if (reverse_atom_hash)
    return g_hash_table_lookup (reverse_atom_hash, GUINT_TO_POINTER (atom));
  else
    return NULL;
}

static GdkFilterReturn
filter_func (GdkXEvent  *gdkxevent,
             GdkEvent   *event,
             gpointer    data)
{
  XEvent *xevent = gdkxevent;
  int i;
  
  switch (xevent->type)
    {
    case PropertyNotify:
      {
        WnckScreen *screen;
        
        screen = wnck_screen_get_for_root (xevent->xany.window);
        if (screen != NULL)
          _wnck_screen_process_property_notify (screen, xevent);
        else
          {
            WnckWindow *window;
            WnckApplication *app;

            window = wnck_window_get (xevent->xany.window);
            app = wnck_application_get (xevent->xany.window);

            if (app)
              _wnck_application_process_property_notify (app, xevent);
            
            if (window)
              _wnck_window_process_property_notify (window, xevent);
          }
      }
      break;

    case ConfigureNotify:
      {
        WnckWindow *window;
        
        window = wnck_window_get (xevent->xconfigure.window);
        
        if (window)
          _wnck_window_process_configure_notify (window, xevent);
      }
      break;

    case SelectionClear:
      {
        _wnck_desktop_layout_manager_process_event (xevent);
      }
      break;

    case ClientMessage:
      /* We're cheating as officially libsn requires
       * us to send all events through sn_display_process_event
       */
      i = 0;
      while (i < ScreenCount (gdk_display))
        {
          WnckScreen *s;

          s = _wnck_screen_get_existing (i);
          if (s != NULL)
            sn_display_process_event (_wnck_screen_get_sn_display (s),
                                      xevent);
          
          ++i;
        }
      break;
    }
  
  return GDK_FILTER_CONTINUE;
}

void
_wnck_event_filter_init (void)
{
  static gboolean initialized = FALSE;

  if (!initialized)
    {
      gdk_window_add_filter (NULL, filter_func, NULL);
      initialized = TRUE;
    }
}

int
_wnck_xid_equal (gconstpointer v1,
                 gconstpointer v2)
{
  return *((const gulong*) v1) == *((const gulong*) v2);
}

guint
_wnck_xid_hash (gconstpointer v)
{
  gulong val = * (const gulong *) v;

  /* I'm not sure this works so well. */
#if G_SIZEOF_LONG > 4
  return (guint) (val ^ (val >> 32));
#else
  return val;
#endif
}

void
_wnck_iconify (Window xwindow)
{
  _wnck_error_trap_push ();
  XIconifyWindow (gdk_display, xwindow, DefaultScreen (gdk_display));
  _wnck_error_trap_pop ();
}

void
_wnck_deiconify (Window xwindow)
{
  /* We need special precautions, because GDK doesn't like
   * XMapWindow() called on its windows, need to use the
   * GDK functions
   */
  GdkWindow *gdkwindow;

  gdkwindow = gdk_xid_table_lookup (xwindow);

  _wnck_error_trap_push ();
  if (gdkwindow)
    gdk_window_show (gdkwindow);
  else
    XMapRaised (gdk_display, xwindow);
  _wnck_error_trap_pop ();
}

/* Sends a request to the window manager. */
void
_wnck_send_client_message (Screen     *screen,
                           Window      xwindow,
                           const char *message,
                           long        data0,
                           long        data1,
                           long        data2,
                           long        data3,
                           long        data4)
{
  XEvent xev;

  xev.xclient.type = ClientMessage;
  xev.xclient.serial = 0;
  xev.xclient.send_event = True;
  xev.xclient.display = gdk_display;
  xev.xclient.window = xwindow;
  xev.xclient.message_type = _wnck_atom_get (message);
  xev.xclient.format = 32;
  xev.xclient.data.l[0] = data0;
  xev.xclient.data.l[1] = data1;
  xev.xclient.data.l[2] = data2;
  xev.xclient.data.l[3] = data3;
  xev.xclient.data.l[4] = data4;

  XSendEvent (gdk_display,
              RootWindowOfScreen (screen),
              False,
              SubstructureRedirectMask | SubstructureNotifyMask,
              &xev);
}

void
_wnck_close (Screen *screen,
	     Window  xwindow,
	     Time    timestamp)
{
  _wnck_send_client_message (screen, xwindow, "_NET_CLOSE_WINDOW", timestamp, 0, 0, 0, 0);
}

#define _NET_WM_MOVERESIZE_SIZE_TOPLEFT      0
#define _NET_WM_MOVERESIZE_SIZE_TOP          1
#define _NET_WM_MOVERESIZE_SIZE_TOPRIGHT     2
#define _NET_WM_MOVERESIZE_SIZE_RIGHT        3
#define _NET_WM_MOVERESIZE_SIZE_BOTTOMRIGHT  4
#define _NET_WM_MOVERESIZE_SIZE_BOTTOM       5
#define _NET_WM_MOVERESIZE_SIZE_BOTTOMLEFT   6
#define _NET_WM_MOVERESIZE_SIZE_LEFT         7
#define _NET_WM_MOVERESIZE_MOVE              8
#define _NET_WM_MOVERESIZE_SIZE_KEYBOARD     9
#define _NET_WM_MOVERESIZE_MOVE_KEYBOARD    10

void
_wnck_keyboard_move (Screen *screen,
                     Window  xwindow)
{
  _wnck_send_client_message (screen, xwindow, "_NET_WM_MOVERESIZE", 0, 0, _NET_WM_MOVERESIZE_MOVE_KEYBOARD, 0, 0);
}

void
_wnck_keyboard_size (Screen *screen,
                     Window  xwindow)
{
  _wnck_send_client_message (screen, xwindow, "_NET_WM_MOVERESIZE", 0, 0, _NET_WM_MOVERESIZE_SIZE_KEYBOARD, 0, 0);
}

void
_wnck_change_state (Screen  *screen,
		    Window   xwindow,
                    gboolean add,
                    Atom     state1,
                    Atom     state2)
{
#define _NET_WM_STATE_REMOVE        0    /* remove/unset property */
#define _NET_WM_STATE_ADD           1    /* add/set property */
#define _NET_WM_STATE_TOGGLE        2    /* toggle property  */  

  _wnck_send_client_message (screen, xwindow, "_NET_WM_STATE", add ? _NET_WM_STATE_ADD : _NET_WM_STATE_REMOVE, state1, state2, 0, 0);
}

void
_wnck_change_workspace (Screen     *screen,
			Window      xwindow,
                        int         new_space)
{
  _wnck_send_client_message (screen, xwindow, "_NET_WM_DESKTOP", new_space, 0, 0, 0, 0);
}

void
_wnck_activate (Screen *screen,
                Window  xwindow,
                Time    timestamp)
{
  if (timestamp == 0)
    g_warning ("Received a timestamp of 0; window activation may not "
               "function properly.\n");

  _wnck_send_client_message (screen, xwindow, "_NET_ACTIVE_WINDOW", 2, timestamp, 0, 0, 0);
}

void
_wnck_activate_workspace (Screen *screen,
                          int     new_active_space,
                          Time    timestamp)
{
  _wnck_send_client_message (screen, RootWindowOfScreen (screen), "_NET_CURRENT_DESKTOP", new_active_space, timestamp, 0, 0, 0);
}

void
_wnck_change_viewport (Screen *screen,
		       int     x,
		       int     y)
{
  _wnck_send_client_message (screen, RootWindowOfScreen (screen), "_NET_DESKTOP_VIEWPORT", x, y, 0, 0, 0);
}

void
_wnck_toggle_showing_desktop (Screen  *screen,
                              gboolean show)
{
  _wnck_send_client_message (screen, RootWindowOfScreen (screen), "_NET_SHOWING_DESKTOP", show != FALSE, 0, 0, 0, 0);
}

Window
_wnck_get_group_leader (Window xwindow)
{
  XWMHints *hints;
  Window ret;
  
  _wnck_error_trap_push ();
  hints = XGetWMHints (gdk_display, xwindow);
  _wnck_error_trap_pop ();

  /* default to window being its own leader */
  ret = xwindow;
  
  if (hints &&
      (hints->flags & WindowGroupHint))
    ret = hints->window_group;

  if (hints)
    XFree (hints);

  return ret;
}

char*
_wnck_get_session_id (Window xwindow)
{
  Window client_leader;
  
  client_leader = None;
  _wnck_get_window (xwindow,
                    _wnck_atom_get ("WM_CLIENT_LEADER"),
                    &client_leader);

  if (client_leader == None)
    return NULL;

  return get_string_property_latin1 (client_leader,
                                     _wnck_atom_get ("SM_CLIENT_ID"));
}

int
_wnck_get_pid (Window xwindow)
{
  int val;

  if (!_wnck_get_cardinal (xwindow,
                           _wnck_atom_get ("_NET_WM_PID"),
                           &val))
    return 0;
  else
    return val;
}

char*
_wnck_get_name (Window xwindow)
{
  char *name;
  
  name = _wnck_get_utf8_property (xwindow,
                                  _wnck_atom_get ("_NET_WM_VISIBLE_NAME"));

  if (name == NULL)
    name = _wnck_get_utf8_property (xwindow,
                                    _wnck_atom_get ("_NET_WM_NAME"));

  if (name == NULL)
    name = _wnck_get_text_property (xwindow,
                                    XA_WM_NAME);

  return name;
}

char*
_wnck_latin1_to_utf8 (const char *latin1)
{
  GString *str;
  const char *p;
  
  str = g_string_new (NULL);

  p = latin1;
  while (*p)
    {
      g_string_append_unichar (str, (guchar) *p);
      ++p;
    }

  return g_string_free (str, FALSE);
}

char*
_wnck_get_res_class_utf8 (Window xwindow)
{
  char *res_class;

  _wnck_get_wmclass (xwindow, &res_class, NULL);

  return res_class;
}

void
_wnck_get_wmclass (Window xwindow,
                   char **res_class,
                   char **res_name)
{
  XClassHint ch;
  
  _wnck_error_trap_push ();

  ch.res_name = NULL;
  ch.res_class = NULL;

  XGetClassHint (gdk_display, xwindow,
                 &ch);

  _wnck_error_trap_pop ();
  
  if (res_class)
    *res_class = NULL;

  if (res_name)
    *res_name = NULL;
  
  if (ch.res_name)
    {
      if (res_name)
        *res_name = _wnck_latin1_to_utf8 (ch.res_name);
      
      XFree (ch.res_name);
    }

  if (ch.res_class)
    {
      if (res_class)
        *res_class = _wnck_latin1_to_utf8 (ch.res_class);
      
      XFree (ch.res_class);
    }
}

void
_wnck_select_input (Window xwindow,
                    int    mask)
{
  GdkWindow *gdkwindow;
  
  gdkwindow = gdk_xid_table_lookup (xwindow);

  _wnck_error_trap_push ();
  if (gdkwindow)
    {
      /* Avoid breaking GDK's setup,
       * this somewhat relies on people setting
       * event masks right after realization
       * and not changing them again
       */
      XWindowAttributes attrs;
      XGetWindowAttributes (gdk_display, xwindow, &attrs);
      mask |= attrs.your_event_mask;
    }
  
  XSelectInput (gdk_display, xwindow, mask);
  _wnck_error_trap_pop ();
}
  
/* The icon-reading code is copied
 * from metacity, please sync bugfixes
 */
static gboolean
read_icon_size (const gulong *data,
                gulong        nitems,
                int          *width,
                int          *height)
{
  if (nitems < 3)
    return FALSE; /* no space for the size */

  if (data[0] == 0 || data[0] > G_MAXSHORT ||
      data[1] == 0 || data[1] > G_MAXSHORT ||
      data[0] * data[1] > nitems - 2)
    return FALSE; /* not enough data */

  *width = data[0];
  *height = data[1];

  return TRUE;
}

static gboolean
find_largest_sizes (gulong *data,
                    gulong  nitems,
                    int    *width,
                    int    *height)
{
  *width = 0;
  *height = 0;

  while (nitems > 0)
    {
      int w, h;

      if (!read_icon_size (data, nitems, &w, &h))
        return FALSE;

      *width = MAX (w, *width);
      *height = MAX (h, *height);

      data += (w * h) + 2;
      nitems -= (w * h) + 2;
    }

  return TRUE;
}

static gboolean
find_best_size (gulong  *data,
                gulong   nitems,
                int      ideal_width,
                int      ideal_height,
                int     *width,
                int     *height,
                gulong **start)
{
  int best_w;
  int best_h;
  gulong *best_start;
  int max_width, max_height;
  
  *width = 0;
  *height = 0;
  *start = NULL;

  if (!find_largest_sizes (data, nitems, &max_width, &max_height))
    return FALSE;

  if (ideal_width < 0)
    ideal_width = max_width;
  if (ideal_height < 0)
    ideal_height = max_height;
  
  best_w = 0;
  best_h = 0;
  best_start = NULL;
  
  while (nitems > 0)
    {
      int w, h;
      gboolean replace;

      replace = FALSE;
      
      if (!read_icon_size (data, nitems, &w, &h))
        return FALSE;

      if (best_start == NULL)
        {
          replace = TRUE;
        }
      else
        {
          /* work with averages */
          const int ideal_size = (ideal_width + ideal_height) / 2;
          int best_size = (best_w + best_h) / 2;
          int this_size = (w + h) / 2;
          
          /* larger than desired is always better than smaller */
          if (best_size < ideal_size &&
              this_size >= ideal_size)
            replace = TRUE;
          /* if we have too small, pick anything bigger */
          else if (best_size < ideal_size &&
                   this_size > best_size)
            replace = TRUE;
          /* if we have too large, pick anything smaller
           * but still >= the ideal
           */
          else if (best_size > ideal_size &&
                   this_size >= ideal_size &&
                   this_size < best_size)
            replace = TRUE;
        }

      if (replace)
        {
          best_start = data + 2;
          best_w = w;
          best_h = h;
        }

      data += (w * h) + 2;
      nitems -= (w * h) + 2;
    }

  if (best_start)
    {
      *start = best_start;
      *width = best_w;
      *height = best_h;
      return TRUE;
    }
  else
    return FALSE;
}

static void
argbdata_to_pixdata (gulong *argb_data, int len, guchar **pixdata)
{
  guchar *p;
  int i;
  
  *pixdata = g_new (guchar, len * 4);
  p = *pixdata;

  /* One could speed this up a lot. */
  i = 0;
  while (i < len)
    {
      guint argb;
      guint rgba;
      
      argb = argb_data[i];
      rgba = (argb << 8) | (argb >> 24);
      
      *p = rgba >> 24;
      ++p;
      *p = (rgba >> 16) & 0xff;
      ++p;
      *p = (rgba >> 8) & 0xff;
      ++p;
      *p = rgba & 0xff;
      ++p;
      
      ++i;
    }
}

static gboolean
read_rgb_icon (Window         xwindow,
               int            ideal_width,
               int            ideal_height,
               int            ideal_mini_width,
               int            ideal_mini_height,
               int           *width,
               int           *height,
               guchar       **pixdata,
               int           *mini_width,
               int           *mini_height,
               guchar       **mini_pixdata)
{
  guchar *property;
  gulong nitems;
  gulong *data;
  gulong *best;
  int w, h;
  gulong *best_mini;
  int mini_w, mini_h;

  if (!get_property (xwindow, _wnck_atom_get ("_NET_WM_ICON"), XA_CARDINAL, 32, &property, &nitems))
    return FALSE;

  data = (gulong *) property;

  if (!find_best_size (data, nitems,
                       ideal_width, ideal_height,
                       &w, &h, &best))
    {
      XFree (data);
      return FALSE;
    }

  if (!find_best_size (data, nitems,
                       ideal_mini_width, ideal_mini_height,
                       &mini_w, &mini_h, &best_mini))
    {
      XFree (data);
      return FALSE;
    }
  
  *width = w;
  *height = h;

  *mini_width = mini_w;
  *mini_height = mini_h;

  argbdata_to_pixdata (best, w * h, pixdata);
  argbdata_to_pixdata (best_mini, mini_w * mini_h, mini_pixdata);

  XFree (data);
  
  return TRUE;
}

static void
free_pixels (guchar *pixels, gpointer data)
{
  g_free (pixels);
}

static void
get_pixmap_geometry (Pixmap       pixmap,
                     int         *w,
                     int         *h,
                     int         *d)
{
  Window root_ignored;
  int x_ignored, y_ignored;
  guint width = 1, height = 1;
  guint border_width_ignored;
  guint depth = 1;

  XGetGeometry (gdk_display,
                pixmap, &root_ignored, &x_ignored, &y_ignored,
                &width, &height, &border_width_ignored, &depth);

  if (w)
    *w = width;
  if (h)
    *h = height;
  if (d)
    *d = depth;
}

static GdkPixbuf*
apply_mask (GdkPixbuf *pixbuf,
            GdkPixbuf *mask)
{
  int w, h;
  int i, j;
  GdkPixbuf *with_alpha;
  guchar *src;
  guchar *dest;
  int src_stride;
  int dest_stride;
  
  w = MIN (gdk_pixbuf_get_width (mask), gdk_pixbuf_get_width (pixbuf));
  h = MIN (gdk_pixbuf_get_height (mask), gdk_pixbuf_get_height (pixbuf));
  
  with_alpha = gdk_pixbuf_add_alpha (pixbuf, FALSE, 0, 0, 0);

  dest = gdk_pixbuf_get_pixels (with_alpha);
  src = gdk_pixbuf_get_pixels (mask);

  dest_stride = gdk_pixbuf_get_rowstride (with_alpha);
  src_stride = gdk_pixbuf_get_rowstride (mask);
  
  i = 0;
  while (i < h)
    {
      j = 0;
      while (j < w)
        {
          guchar *s = src + i * src_stride + j * 3;
          guchar *d = dest + i * dest_stride + j * 4;
          
          /* s[0] == s[1] == s[2], they are 255 if the bit was set, 0
           * otherwise
           */
          if (s[0] == 0)
            d[3] = 0;   /* transparent */
          else
            d[3] = 255; /* opaque */
          
          ++j;
        }
      
      ++i;
    }

  return with_alpha;
}

static GdkColormap*
get_cmap (GdkPixmap *pixmap)
{
  GdkColormap *cmap;

  cmap = gdk_drawable_get_colormap (pixmap);
  if (cmap)
    g_object_ref (G_OBJECT (cmap));

  if (cmap == NULL)
    {
      if (gdk_drawable_get_depth (pixmap) == 1)
        {
          /* try null cmap */
          cmap = NULL;
        }
      else
        {
          /* Try system cmap */
          GdkScreen *screen = gdk_drawable_get_screen (GDK_DRAWABLE (pixmap));
          cmap = gdk_screen_get_system_colormap (screen);
          g_object_ref (G_OBJECT (cmap));
        }
    }

  /* Be sure we aren't going to blow up due to visual mismatch */
  if (cmap &&
      (gdk_colormap_get_visual (cmap)->depth !=
       gdk_drawable_get_depth (pixmap)))
    g_clear_object (&cmap);
  
  return cmap;
}

GdkPixbuf*
_wnck_gdk_pixbuf_get_from_pixmap (GdkPixbuf   *dest,
                                  Pixmap       xpixmap,
                                  int          src_x,
                                  int          src_y,
                                  int          dest_x,
                                  int          dest_y,
                                  int          width,
                                  int          height)
{
  GdkDrawable *drawable;
  GdkPixbuf *retval;
  GdkColormap *cmap;
  
  retval = NULL;
  
  drawable = gdk_xid_table_lookup (xpixmap);

  if (drawable)
    g_object_ref (G_OBJECT (drawable));
  else
    drawable = gdk_pixmap_foreign_new (xpixmap);

  cmap = get_cmap (drawable);

  /* GDK is supposed to do this but doesn't in GTK 2.0.2,
   * fixed in 2.0.3
   */
  if (width < 0)
    gdk_drawable_get_size (drawable, &width, NULL);
  if (height < 0)
    gdk_drawable_get_size (drawable, NULL, &height);
  
  retval = gdk_pixbuf_get_from_drawable (dest,
                                         drawable,
                                         cmap,
                                         src_x, src_y,
                                         dest_x, dest_y,
                                         width, height);

  if (cmap)
    g_object_unref (G_OBJECT (cmap));
  g_object_unref (G_OBJECT (drawable));

  return retval;
}

static gboolean
try_pixmap_and_mask (Pixmap      src_pixmap,
                     Pixmap      src_mask,
                     GdkPixbuf **iconp,
                     int         ideal_width,
                     int         ideal_height,
                     GdkPixbuf **mini_iconp,
                     int         ideal_mini_width,
                     int         ideal_mini_height)
{
  GdkPixbuf *unscaled = NULL;
  GdkPixbuf *mask = NULL;
  int w, h;

  if (src_pixmap == None)
    return FALSE;
      
  _wnck_error_trap_push ();

  get_pixmap_geometry (src_pixmap, &w, &h, NULL);
      
  unscaled = _wnck_gdk_pixbuf_get_from_pixmap (NULL,
                                               src_pixmap,
                                               0, 0, 0, 0,
                                               w, h);

  if (unscaled && src_mask != None)
    {
      get_pixmap_geometry (src_mask, &w, &h, NULL);
      mask = _wnck_gdk_pixbuf_get_from_pixmap (NULL,
                                               src_mask,
                                               0, 0, 0, 0,
                                               w, h);
    }
  
  _wnck_error_trap_pop ();

  if (mask)
    {
      GdkPixbuf *masked;
      
      masked = apply_mask (unscaled, mask);
      g_object_unref (G_OBJECT (unscaled));
      unscaled = masked;

      g_object_unref (G_OBJECT (mask));
      mask = NULL;
    }
  
  if (unscaled)
    {
      *iconp =
        gdk_pixbuf_scale_simple (unscaled,
                                 ideal_width > 0 ? ideal_width :
                                 gdk_pixbuf_get_width (unscaled),
                                 ideal_height > 0 ? ideal_height :
                                 gdk_pixbuf_get_height (unscaled),
                                 GDK_INTERP_BILINEAR);
      *mini_iconp =
        gdk_pixbuf_scale_simple (unscaled,
                                 ideal_mini_width > 0 ? ideal_mini_width :
                                 gdk_pixbuf_get_width (unscaled),
                                 ideal_mini_height > 0 ? ideal_mini_height :
                                 gdk_pixbuf_get_height (unscaled),
                                 GDK_INTERP_BILINEAR);      
      
      g_object_unref (G_OBJECT (unscaled));
      return TRUE;
    }
  else
    return FALSE;
}

static void
get_kwm_win_icon (Window  xwindow,
                  Pixmap *pixmap,
                  Pixmap *mask)
{
  Atom kwm_win_icon;
  gulong *icons;
  int n_icons;

  *pixmap = None;
  *mask = None;

  kwm_win_icon = _wnck_atom_get ("KWM_WIN_ICON");
  if (!get_items (xwindow, kwm_win_icon, kwm_win_icon, &icons, &n_icons))
    return;

  if (n_icons >= 2)
    {
      *pixmap = icons[0];
      *mask = icons[1];
    }

  g_free (icons);
}

typedef enum
{
  /* These MUST be in ascending order of preference;
   * i.e. if we get _NET_WM_ICON and already have
   * WM_HINTS, we prefer _NET_WM_ICON
   */
  USING_NO_ICON,
  USING_FALLBACK_ICON,
  USING_DESKTOP_ICON,
  USING_KWM_WIN_ICON,
  USING_WM_HINTS,
  USING_NET_WM_ICON
} IconOrigin;

struct _WnckIconCache
{
  IconOrigin origin;
  Pixmap prev_pixmap;
  Pixmap prev_mask;
  GdkPixbuf *icon;
  GdkPixbuf *mini_icon;
  int ideal_width;
  int ideal_height;
  int ideal_mini_width;
  int ideal_mini_height;
  guint want_fallback : 1;
  /* TRUE if these props have changed */
  guint desktop_icon_dirty : 1;
  guint wm_hints_dirty : 1;
  guint kwm_win_icon_dirty : 1;
  guint net_wm_icon_dirty : 1;  
};

WnckIconCache*
_wnck_icon_cache_new (void)
{
  WnckIconCache *icon_cache;

  icon_cache = g_new (WnckIconCache, 1);

  icon_cache->origin = USING_NO_ICON;
  icon_cache->prev_pixmap = None;
  icon_cache->prev_mask = None;
  icon_cache->icon = NULL;
  icon_cache->mini_icon = NULL;
  icon_cache->ideal_width = -1; /* won't be a legit width */
  icon_cache->ideal_height = -1;
  icon_cache->ideal_mini_width = -1;
  icon_cache->ideal_mini_height = -1;
  icon_cache->want_fallback = TRUE;
  icon_cache->desktop_icon_dirty = TRUE;
  icon_cache->wm_hints_dirty = TRUE;
  icon_cache->kwm_win_icon_dirty = TRUE;
  icon_cache->net_wm_icon_dirty = TRUE;
  
  return icon_cache;
}

static void
clear_icon_cache (WnckIconCache *icon_cache,
                  gboolean       dirty_all)
{
  if (icon_cache->icon)
    g_object_unref (G_OBJECT (icon_cache->icon));
  icon_cache->icon = NULL;
  
  if (icon_cache->mini_icon)
    g_object_unref (G_OBJECT (icon_cache->mini_icon));
  icon_cache->mini_icon = NULL;

  icon_cache->origin = USING_NO_ICON;

  if (dirty_all)
    {
      icon_cache->desktop_icon_dirty = TRUE;
      icon_cache->wm_hints_dirty = TRUE;
      icon_cache->kwm_win_icon_dirty = TRUE;
      icon_cache->net_wm_icon_dirty = TRUE;
    }
}

void
_wnck_icon_cache_free (WnckIconCache *icon_cache)
{
  clear_icon_cache (icon_cache, FALSE);
  
  g_free (icon_cache);
}

void
_wnck_icon_cache_property_changed (WnckIconCache *icon_cache,
                                   Atom           atom)
{  
  if (atom == _wnck_atom_get ("_NET_WM_ICON"))
    icon_cache->net_wm_icon_dirty = TRUE;
  else if (atom == _wnck_atom_get ("KWM_WIN_ICON"))
    icon_cache->kwm_win_icon_dirty = TRUE;
  else if (atom == _wnck_atom_get ("WM_HINTS"))
    icon_cache->wm_hints_dirty = TRUE;
  else if (atom == XA_WM_CLASS ||
           atom == _wnck_atom_get ("_GTK_APPLICATION_ID"))
    icon_cache->desktop_icon_dirty = TRUE;
}

gboolean
_wnck_icon_cache_get_icon_invalidated (WnckIconCache *icon_cache)
{
  if (icon_cache->origin <= USING_DESKTOP_ICON &&
      icon_cache->desktop_icon_dirty)
    return TRUE;
  else if (icon_cache->origin <= USING_KWM_WIN_ICON &&
           icon_cache->kwm_win_icon_dirty)
    return TRUE;
  else if (icon_cache->origin <= USING_WM_HINTS &&
           icon_cache->wm_hints_dirty)
    return TRUE;
  else if (icon_cache->origin <= USING_NET_WM_ICON &&
           icon_cache->net_wm_icon_dirty)
    return TRUE;
  else if (icon_cache->origin < USING_FALLBACK_ICON &&
           icon_cache->want_fallback)
    return TRUE;
  else if (icon_cache->origin == USING_NO_ICON)
    return TRUE;
  else if (icon_cache->origin == USING_FALLBACK_ICON &&
           !icon_cache->want_fallback)
    return TRUE;
  else
    return FALSE;
}

void
_wnck_icon_cache_set_want_fallback (WnckIconCache *icon_cache,
                                    gboolean       setting)
{
  icon_cache->want_fallback = setting;
}

gboolean
_wnck_icon_cache_get_is_fallback (WnckIconCache *icon_cache)
{
  return icon_cache->origin == USING_FALLBACK_ICON;
}

static void
replace_cache (WnckIconCache *icon_cache,
               IconOrigin     origin,
               GdkPixbuf     *new_icon,
               GdkPixbuf     *new_mini_icon)
{
  clear_icon_cache (icon_cache, FALSE);
  
  icon_cache->origin = origin;

  if (new_icon)
    g_object_ref (G_OBJECT (new_icon));

  icon_cache->icon = new_icon;

  if (new_mini_icon)
    g_object_ref (G_OBJECT (new_mini_icon));

  icon_cache->mini_icon = new_mini_icon;
}

static GdkPixbuf*
scaled_from_pixdata (guchar *pixdata,
                     int     w,
                     int     h,
                     int     new_w,
                     int     new_h)
{
  GdkPixbuf *src;
  GdkPixbuf *dest;
  
  src = gdk_pixbuf_new_from_data (pixdata,
                                  GDK_COLORSPACE_RGB,
                                  TRUE,
                                  8,
                                  w, h, w * 4,
                                  free_pixels, 
                                  NULL);

  if (src == NULL)
    return NULL;

  if (w != h)
    {
      GdkPixbuf *tmp;
      int size;
      
      size = MAX (w, h);
      
      tmp = gdk_pixbuf_new (GDK_COLORSPACE_RGB, TRUE, 8, size, size);
      
      if (tmp != NULL)
	{
	  gdk_pixbuf_fill (tmp, 0);
	  gdk_pixbuf_copy_area (src, 0, 0, w, h,
				tmp,
				(size - w) / 2, (size - h) / 2);
	  
	  g_object_unref (src);
	  src = tmp;
	}
    }
  
  if (w != new_w || h != new_h)
    {
      dest = gdk_pixbuf_scale_simple (src, new_w, new_h, GDK_INTERP_BILINEAR);
      
      g_object_unref (G_OBJECT (src));
    }
  else
    {
      dest = src;
    }

  return dest;
}

static GdkPixbuf *
load_themed_or_file_icon (GtkIconTheme *theme,
                          const char   *icon_name,
                          int           ideal_width,
                          int           ideal_height)
{
  GdkPixbuf *pixbuf = NULL;
  int size;

  if (icon_name == NULL || *icon_name == '\0')
    return NULL;

  size = MAX (ideal_width, ideal_height);
  if (size <= 0)
    size = 32;

  if (g_path_is_absolute (icon_name))
    {
      pixbuf = gdk_pixbuf_new_from_file_at_size (icon_name,
                                                 ideal_width > 0 ? ideal_width : size,
                                                 ideal_height > 0 ? ideal_height : size,
                                                 NULL);
    }
  else if (theme != NULL)
    {
      pixbuf = gtk_icon_theme_load_icon (theme,
                                         icon_name,
                                         size,
                                         GTK_ICON_LOOKUP_USE_BUILTIN | GTK_ICON_LOOKUP_FORCE_SIZE,
                                         NULL);
      if (pixbuf == NULL)
        {
          const char *dot = strrchr (icon_name, '.');
          if (dot != NULL &&
              (g_ascii_strcasecmp (dot, ".png") == 0 ||
               g_ascii_strcasecmp (dot, ".svg") == 0 ||
               g_ascii_strcasecmp (dot, ".xpm") == 0))
            {
              char *stem = g_strndup (icon_name, (gsize) (dot - icon_name));
              pixbuf = gtk_icon_theme_load_icon (theme,
                                                 stem,
                                                 size,
                                                 GTK_ICON_LOOKUP_USE_BUILTIN | GTK_ICON_LOOKUP_FORCE_SIZE,
                                                 NULL);
              g_free (stem);
            }
        }

      if (pixbuf == NULL)
        {
          char *pixmap_path = g_build_filename ("/usr/share/pixmaps", icon_name, NULL);
          if (g_file_test (pixmap_path, G_FILE_TEST_IS_REGULAR))
            pixbuf = gdk_pixbuf_new_from_file_at_size (pixmap_path,
                                                       ideal_width > 0 ? ideal_width : size,
                                                       ideal_height > 0 ? ideal_height : size,
                                                       NULL);
          g_free (pixmap_path);
        }
    }

  if (pixbuf != NULL && ideal_width > 0 && ideal_height > 0 &&
      (gdk_pixbuf_get_width (pixbuf) != ideal_width ||
       gdk_pixbuf_get_height (pixbuf) != ideal_height))
    {
      GdkPixbuf *scaled = gdk_pixbuf_scale_simple (pixbuf,
                                                   ideal_width,
                                                   ideal_height,
                                                   GDK_INTERP_BILINEAR);
      g_object_unref (pixbuf);
      pixbuf = scaled;
    }

  return pixbuf;
}

static char *
read_icon_key_from_desktop_file (const char *path,
                                 const char *match_a,
                                 const char *match_b,
                                 gboolean    require_wmclass_match)
{
  GKeyFile *kf;
  char *icon = NULL;

  kf = g_key_file_new ();
  if (g_key_file_load_from_file (kf, path, G_KEY_FILE_NONE, NULL))
    {
      gboolean matched = !require_wmclass_match;

      if (require_wmclass_match)
        {
          char *wmclass = g_key_file_get_string (kf, "Desktop Entry", "StartupWMClass", NULL);
          if (wmclass != NULL)
            {
              if ((match_a != NULL && g_ascii_strcasecmp (wmclass, match_a) == 0) ||
                  (match_b != NULL && g_ascii_strcasecmp (wmclass, match_b) == 0))
                matched = TRUE;
              g_free (wmclass);
            }
        }

      if (matched)
        icon = g_key_file_get_string (kf, "Desktop Entry", "Icon", NULL);
    }

  g_key_file_free (kf);
  return icon;
}

static char *
find_icon_name_from_desktop_files (const char *app_id,
                                   const char *res_name,
                                   const char *res_class)
{
  const char *const *sys_dirs;
  GPtrArray *app_dirs;
  const char *candidates[5];
  char *lower_name = NULL;
  char *lower_class = NULL;
  int n_cand = 0;
  guint d;
  int c;
  char *icon = NULL;

  if (app_id && *app_id)
    candidates[n_cand++] = app_id;
  if (res_name && *res_name)
    {
      candidates[n_cand++] = res_name;
      lower_name = g_ascii_strdown (res_name, -1);
      if (strcmp (lower_name, res_name) != 0)
        candidates[n_cand++] = lower_name;
    }
  if (res_class && *res_class)
    {
      candidates[n_cand++] = res_class;
      lower_class = g_ascii_strdown (res_class, -1);
      if (strcmp (lower_class, res_class) != 0)
        candidates[n_cand++] = lower_class;
    }

  app_dirs = g_ptr_array_new ();
  g_ptr_array_add (app_dirs, g_build_filename (g_get_user_data_dir (), "applications", NULL));
  sys_dirs = g_get_system_data_dirs ();
  for (d = 0; sys_dirs != NULL && sys_dirs[d] != NULL; d++)
    g_ptr_array_add (app_dirs, g_build_filename (sys_dirs[d], "applications", NULL));
  g_ptr_array_add (app_dirs, g_strdup ("/var/lib/flatpak/exports/share/applications"));

  /* Fast pass: direct <id>.desktop lookup */
  for (d = 0; d < app_dirs->len && icon == NULL; d++)
    {
      const char *dir = g_ptr_array_index (app_dirs, d);
      for (c = 0; c < n_cand && icon == NULL; c++)
        {
          char *fname = g_strconcat (candidates[c], ".desktop", NULL);
          char *path = g_build_filename (dir, fname, NULL);
          if (g_file_test (path, G_FILE_TEST_IS_REGULAR))
            icon = read_icon_key_from_desktop_file (path, NULL, NULL, FALSE);
          g_free (path);
          g_free (fname);
        }
    }

  /* Fallback pass: match StartupWMClass across installed .desktop files */
  for (d = 0; d < app_dirs->len && icon == NULL; d++)
    {
      const char *dir_path = g_ptr_array_index (app_dirs, d);
      GDir *gdir = g_dir_open (dir_path, 0, NULL);
      const char *entry;

      if (gdir == NULL)
        continue;

      while ((entry = g_dir_read_name (gdir)) != NULL && icon == NULL)
        {
          char *path;
          if (!g_str_has_suffix (entry, ".desktop"))
            continue;
          path = g_build_filename (dir_path, entry, NULL);
          icon = read_icon_key_from_desktop_file (path, res_class, res_name, TRUE);
          g_free (path);
        }

      g_dir_close (gdir);
    }

  for (d = 0; d < app_dirs->len; d++)
    g_free (g_ptr_array_index (app_dirs, d));
  g_ptr_array_free (app_dirs, TRUE);
  g_free (lower_name);
  g_free (lower_class);

  return icon;
}

static gboolean
try_desktop_icon (Window      xwindow,
                  GdkPixbuf **iconp,
                  int         ideal_width,
                  int         ideal_height,
                  GdkPixbuf **mini_iconp,
                  int         ideal_mini_width,
                  int         ideal_mini_height)
{
  GtkIconTheme *theme;
  XClassHint ch;
  char *app_id = NULL;
  char *res_name = NULL;
  char *res_class = NULL;
  char *lower_name = NULL;
  char *lower_class = NULL;
  char *icon_name = NULL;
  const char *candidates[5];
  int n_cand = 0;
  int i;
  GdkPixbuf *icon = NULL;
  GdkPixbuf *mini_icon = NULL;

  theme = gtk_icon_theme_get_default ();
  if (theme == NULL)
    return FALSE;

  app_id = _wnck_get_utf8_property (xwindow, _wnck_atom_get ("_GTK_APPLICATION_ID"));

  ch.res_name = NULL;
  ch.res_class = NULL;
  _wnck_error_trap_push ();
  if (XGetClassHint (gdk_display, xwindow, &ch))
    {
      res_name = ch.res_name ? g_strdup (ch.res_name) : NULL;
      res_class = ch.res_class ? g_strdup (ch.res_class) : NULL;
      if (ch.res_name)
        XFree (ch.res_name);
      if (ch.res_class)
        XFree (ch.res_class);
    }
  _wnck_error_trap_pop ();

  if (app_id && *app_id)
    candidates[n_cand++] = app_id;
  if (res_name && *res_name)
    {
      candidates[n_cand++] = res_name;
      lower_name = g_ascii_strdown (res_name, -1);
      if (strcmp (lower_name, res_name) != 0)
        candidates[n_cand++] = lower_name;
    }
  if (res_class && *res_class)
    {
      candidates[n_cand++] = res_class;
      lower_class = g_ascii_strdown (res_class, -1);
      if (strcmp (lower_class, res_class) != 0)
        candidates[n_cand++] = lower_class;
    }

  if (n_cand == 0)
    goto out;

  for (i = 0; i < n_cand; i++)
    {
      if (gtk_icon_theme_has_icon (theme, candidates[i]))
        {
          icon_name = g_strdup (candidates[i]);
          break;
        }
    }

  if (icon_name == NULL)
    icon_name = find_icon_name_from_desktop_files (app_id, res_name, res_class);

  if (icon_name != NULL)
    {
      icon = load_themed_or_file_icon (theme, icon_name, ideal_width, ideal_height);
      mini_icon = load_themed_or_file_icon (theme, icon_name, ideal_mini_width, ideal_mini_height);
    }

out:
  g_free (app_id);
  g_free (res_name);
  g_free (res_class);
  g_free (lower_name);
  g_free (lower_class);
  g_free (icon_name);

  if (icon != NULL && mini_icon != NULL)
    {
      *iconp = icon;
      *mini_iconp = mini_icon;
      return TRUE;
    }

  if (icon != NULL)
    g_object_unref (icon);
  if (mini_icon != NULL)
    g_object_unref (mini_icon);
  return FALSE;
}

gboolean
_wnck_read_icons (Window         xwindow,
                  WnckIconCache *icon_cache,
                  GdkPixbuf    **iconp,
                  int            ideal_width,
                  int            ideal_height,
                  GdkPixbuf    **mini_iconp,
                  int            ideal_mini_width,
                  int            ideal_mini_height)
{
  guchar *pixdata;     
  int w, h;
  guchar *mini_pixdata;
  int mini_w, mini_h;
  Pixmap pixmap;
  Pixmap mask;
  XWMHints *hints;

  /* Return value is whether the icon changed */
  
  g_return_val_if_fail (icon_cache != NULL, FALSE);
  
  *iconp = NULL;
  *mini_iconp = NULL;
  
  if (ideal_width != icon_cache->ideal_width ||
      ideal_height != icon_cache->ideal_height ||
      ideal_mini_width != icon_cache->ideal_mini_width ||
      ideal_mini_height != icon_cache->ideal_mini_height)
    clear_icon_cache (icon_cache, TRUE);
  
  icon_cache->ideal_width = ideal_width;
  icon_cache->ideal_height = ideal_height;
  icon_cache->ideal_mini_width = ideal_mini_width;
  icon_cache->ideal_mini_height = ideal_mini_height;

  if (!_wnck_icon_cache_get_icon_invalidated (icon_cache))
    return FALSE; /* we have no new info to use */
  
  pixdata = NULL;

  /* Our algorithm here assumes that we can't have for example origin
   * < USING_NET_WM_ICON and icon_cache->net_wm_icon_dirty == FALSE
   * unless we have tried to read NET_WM_ICON.
   *
   * Put another way, if an icon origin is not dirty, then we have
   * tried to read it at the current size. If it is dirty, then
   * we haven't done that since the last change.
   */
   
  if (icon_cache->origin <= USING_NET_WM_ICON &&
      icon_cache->net_wm_icon_dirty)

    {
      icon_cache->net_wm_icon_dirty = FALSE;
      
      if (read_rgb_icon (xwindow,
                         ideal_width, ideal_height,
                         ideal_mini_width, ideal_mini_height,
                         &w, &h, &pixdata,
                         &mini_w, &mini_h, &mini_pixdata))
        {
          *iconp = scaled_from_pixdata (pixdata, w, h, ideal_width, ideal_height);
          
          *mini_iconp = scaled_from_pixdata (mini_pixdata, mini_w, mini_h,
                                             ideal_mini_width, ideal_mini_height);

          replace_cache (icon_cache, USING_NET_WM_ICON,
                         *iconp, *mini_iconp);

          return TRUE;
        }
    }

  if (icon_cache->origin <= USING_WM_HINTS &&
      icon_cache->wm_hints_dirty)
    {
      icon_cache->wm_hints_dirty = FALSE;
      
      _wnck_error_trap_push ();
      hints = XGetWMHints (gdk_display, xwindow);
      _wnck_error_trap_pop ();
      pixmap = None;
      mask = None;
      if (hints)
        {
          if (hints->flags & IconPixmapHint)
            pixmap = hints->icon_pixmap;
          if (hints->flags & IconMaskHint)
            mask = hints->icon_mask;

          XFree (hints);
          hints = NULL;
        }

      /* We won't update if pixmap is unchanged;
       * avoids a get_from_drawable() on every geometry
       * hints change
       */
      if ((pixmap != icon_cache->prev_pixmap ||
           mask != icon_cache->prev_mask) &&
          pixmap != None)
        {
          if (try_pixmap_and_mask (pixmap, mask,
                                   iconp, ideal_width, ideal_height,
                                   mini_iconp, ideal_mini_width, ideal_mini_height))
            {
              icon_cache->prev_pixmap = pixmap;
              icon_cache->prev_mask = mask;

              replace_cache (icon_cache, USING_WM_HINTS,
                             *iconp, *mini_iconp);

              return TRUE;
            }
        }
    }

  if (icon_cache->origin <= USING_KWM_WIN_ICON &&
      icon_cache->kwm_win_icon_dirty)
    {
      icon_cache->kwm_win_icon_dirty = FALSE;
      
      get_kwm_win_icon (xwindow, &pixmap, &mask);

      if ((pixmap != icon_cache->prev_pixmap ||
           mask != icon_cache->prev_mask) &&
          pixmap != None)
        {
          if (try_pixmap_and_mask (pixmap, mask,
                                   iconp, ideal_width, ideal_height,
                                   mini_iconp, ideal_mini_width, ideal_mini_height))
            {
              icon_cache->prev_pixmap = pixmap;
              icon_cache->prev_mask = mask;

              replace_cache (icon_cache, USING_KWM_WIN_ICON,
                             *iconp, *mini_iconp);
              
              return TRUE;
            }
        }
    }
  
  if (icon_cache->origin <= USING_DESKTOP_ICON &&
      icon_cache->desktop_icon_dirty)
    {
      icon_cache->desktop_icon_dirty = FALSE;

      if (try_desktop_icon (xwindow,
                            iconp, ideal_width, ideal_height,
                            mini_iconp, ideal_mini_width, ideal_mini_height))
        {
          replace_cache (icon_cache, USING_DESKTOP_ICON,
                         *iconp, *mini_iconp);
          return TRUE;
        }
    }

  if (icon_cache->want_fallback &&
      icon_cache->origin < USING_FALLBACK_ICON)
    {
      _wnck_get_fallback_icons (iconp,
                                ideal_width,
                                ideal_height,
                                mini_iconp,
                                ideal_mini_width,
                                ideal_mini_height);

      replace_cache (icon_cache, USING_FALLBACK_ICON,
                     *iconp, *mini_iconp);

      return TRUE;
    }

  if (!icon_cache->want_fallback &&
      icon_cache->origin == USING_FALLBACK_ICON)
    {
      /* Get rid of current icon */
      clear_icon_cache (icon_cache, FALSE);

      return TRUE;
    }

  /* found nothing new */
  return FALSE;
}


static GdkPixbuf*
default_icon_at_size (int width,
                      int height)
{  

  GdkPixbuf *base;
  
  base = gdk_pixbuf_new_from_resource (WNCK_RESOURCES "default_icon.png", NULL);
  
  g_assert (base);

  if ((width < 0 && height < 0) ||
      (gdk_pixbuf_get_width (base) == width &&
       gdk_pixbuf_get_height (base) == height))
    {
      return base;
    }
  else
    {
      GdkPixbuf *scaled;
      
      scaled = gdk_pixbuf_scale_simple (base,
                                        width > 0 ? width :
                                        gdk_pixbuf_get_width (base),
                                        height > 0 ? height :
                                        gdk_pixbuf_get_height (base),
                                        GDK_INTERP_BILINEAR);
      
      g_object_unref (G_OBJECT (base));
      
      return scaled;
    }
}

void
_wnck_get_fallback_icons (GdkPixbuf **iconp,
                          int         ideal_width,
                          int         ideal_height,
                          GdkPixbuf **mini_iconp,
                          int         ideal_mini_width,
                          int         ideal_mini_height)
{
  if (iconp)
    *iconp = default_icon_at_size (ideal_width > 0 ? ideal_width :
                                   DEFAULT_ICON_WIDTH,
                                   ideal_height > 0 ? ideal_height :
                                   DEFAULT_ICON_HEIGHT);

  if (mini_iconp)
    *mini_iconp = default_icon_at_size (ideal_mini_width > 0 ? ideal_mini_width :
                                        DEFAULT_MINI_ICON_WIDTH,
                                        ideal_mini_height > 0 ? ideal_mini_height :
                                        DEFAULT_MINI_ICON_HEIGHT);
}


void
_wnck_get_window_geometry (Screen *screen,
			   Window  xwindow,
                           int    *xp,
                           int    *yp,
                           int    *widthp,
                           int    *heightp)
{
  int x, y;
  guint width = 1, height = 1, bw, depth;
  Window root_window;
  
  _wnck_error_trap_push ();

  XGetGeometry (gdk_display,
                xwindow,
                &root_window,
                &x, &y, &width, &height, &bw, &depth);
  
  _wnck_error_trap_pop ();

  _wnck_get_window_position (screen, xwindow, xp, yp);

  if (widthp)
    *widthp = width;
  if (heightp)
    *heightp = height;
}

void
_wnck_get_window_position (Screen *screen,
			   Window  xwindow,
                           int    *xp,
                           int    *yp)
{
  int x, y;
  Window child;

  x = 0;
  y = 0;
  
  _wnck_error_trap_push ();
  XTranslateCoordinates (gdk_display,
                         xwindow,
			 RootWindowOfScreen (screen),
                         0, 0,
                         &x, &y, &child);
  _wnck_error_trap_pop ();

  if (xp)
    *xp = x;
  if (yp)
    *yp = y;
}

void
_wnck_set_icon_geometry  (Window xwindow,
			  int    x,
			  int    y,
			  int    width,
			  int    height)
{
  gulong data[4];

  data[0] = x;
  data[1] = y;
  data[2] = width;
  data[3] = height;
  
  _wnck_error_trap_push ();

  XChangeProperty (gdk_display,
		   xwindow,
		   _wnck_atom_get ("_NET_WM_ICON_GEOMETRY"),
		   XA_CARDINAL, 32, PropModeReplace,
		   (guchar *)&data, 4);

  _wnck_error_trap_pop ();
}

void
_wnck_set_dock_type_hint (Window xwindow)
{
  Atom atom;

  atom = _wnck_atom_get ("_NET_WM_WINDOW_TYPE_DOCK");
  
  _wnck_error_trap_push ();

  XChangeProperty (gdk_display,
                   xwindow, 
                   _wnck_atom_get ("_NET_WM_WINDOW_TYPE"),
		   XA_ATOM, 32, PropModeReplace,
		   (guchar *)&atom, 1);

  _wnck_error_trap_pop ();
}

/* orientation of pager */
#define _NET_WM_ORIENTATION_HORZ 0
#define _NET_WM_ORIENTATION_VERT 1

/* starting corner for counting spaces */
#define _NET_WM_TOPLEFT     0
#define _NET_WM_TOPRIGHT    1
#define _NET_WM_BOTTOMRIGHT 2
#define _NET_WM_BOTTOMLEFT  3

void
_wnck_set_desktop_layout (Screen *xscreen,
                          int     rows,
                          int     columns)
{
  gulong data[4];

  /* FIXME: hack, hack, hack so as not
   * to have to add a orientation param
   * to wnck_screen_try_set_workspace_layout.
   *
   * Remove this crack asap.
   */
  g_assert ((rows == 0) || (columns == 0));

  data[0] = (columns == 0) ? _NET_WM_ORIENTATION_HORZ : _NET_WM_ORIENTATION_VERT;
  data[1] = columns;
  data[2] = rows;
  data[3] = _NET_WM_TOPLEFT;
  
  _wnck_error_trap_push ();

  XChangeProperty (gdk_display,
                   RootWindowOfScreen (xscreen),
		   _wnck_atom_get ("_NET_DESKTOP_LAYOUT"),
		   XA_CARDINAL, 32, PropModeReplace,
		   (guchar *)&data, 4);

  _wnck_error_trap_pop ();
}

typedef struct 
{
  Window window;
  Atom timestamp_prop_atom;
} TimeStampInfo;

static Bool
timestamp_predicate (Display *display,
		     XEvent  *xevent,
		     XPointer arg)
{
  TimeStampInfo *info = (TimeStampInfo *)arg;

  if (xevent->type == PropertyNotify &&
      xevent->xproperty.window == info->window &&
      xevent->xproperty.atom == info->timestamp_prop_atom)
    return True;

  return False;
}

/**
 * get_server_time:
 * @display: display from which to get the time
 * @window: a #Window, used for communication with the server.
 *          The window must have PropertyChangeMask in its
 *          events mask or a hang will result.
 * 
 * Routine to get the current X server time stamp. 
 * 
 * Return value: the time stamp.
 **/
static Time
get_server_time (Display *display,
		 Window   window)
{
  unsigned char c = 'a';
  XEvent xevent;
  TimeStampInfo info;

  info.timestamp_prop_atom = XInternAtom  (display, "_TIMESTAMP_PROP", False);
  info.window = window;

  XChangeProperty (display, window,
		   info.timestamp_prop_atom, info.timestamp_prop_atom,
		   8, PropModeReplace, &c, 1);

  XIfEvent (display, &xevent,
	    timestamp_predicate, (XPointer)&info);

  return xevent.xproperty.time;
}

typedef struct
{
  int screen_number;
  int token;
  Window window;
  Atom selection_atom;
  Atom manager_atom;
} LayoutManager;

static GSList *layout_managers = NULL;
static int next_token = 1;

static void
remove_layout_manager (LayoutManager *lm)
{
  XDestroyWindow (gdk_display, lm->window);
  layout_managers = g_slist_remove (layout_managers, lm);
  g_free (lm);
}

int
_wnck_try_desktop_layout_manager (Screen *xscreen,
                                  int     current_token)
{
  GSList *tmp;
  int number;
  Time timestamp;
  XClientMessageEvent xev;  
  char buffer[256];
  LayoutManager *lm;
  
  number = XScreenNumberOfScreen (xscreen);
  
  tmp = layout_managers;
  while (tmp != NULL)
    {
      lm = tmp->data;

      if (number == lm->screen_number)
        {
          if (current_token == lm->token)
            return current_token; /* we still have the selection */
          else
            return WNCK_NO_MANAGER_TOKEN; /* someone else has it */
        }
      
      tmp = tmp->next;
    }
  
  /* No one in-process has the selection at the moment */

  lm = g_new0 (LayoutManager, 1);

  lm->screen_number = number;
  lm->token = next_token;
  ++next_token;

  sprintf (buffer, "_NET_DESKTOP_LAYOUT_S%d", number);
  lm->selection_atom = XInternAtom (gdk_display, buffer, False);
  lm->manager_atom = XInternAtom (gdk_display, "MANAGER", False);

  lm->window = XCreateSimpleWindow (gdk_display,
                                    RootWindowOfScreen (xscreen),
                                    0, 0, 10, 10, 0,
                                    WhitePixel (gdk_display, number),
                                    WhitePixel (gdk_display, number));

  XSelectInput (gdk_display, lm->window, PropertyChangeMask);
  timestamp = get_server_time (gdk_display, lm->window);

  XSetSelectionOwner (gdk_display, lm->selection_atom,
		      lm->window, timestamp);

  /* Check to see if we managed to claim the selection. */

  if (XGetSelectionOwner (gdk_display, lm->selection_atom) !=
      lm->window)
    {
      XDestroyWindow (gdk_display, lm->window);
      g_free (lm);
      return WNCK_NO_MANAGER_TOKEN;
    }
  
  xev.type = ClientMessage;
  xev.window = RootWindow (gdk_display, number);
  xev.message_type = lm->manager_atom;
  xev.format = 32;
  xev.data.l[0] = timestamp;
  xev.data.l[1] = lm->selection_atom;
  xev.data.l[2] = lm->window;
  xev.data.l[3] = 0;	/* manager specific data */
  xev.data.l[4] = 0;	/* manager specific data */
  
  XSendEvent (gdk_display, RootWindow (gdk_display, number),
              False, StructureNotifyMask, (XEvent *)&xev);

  layout_managers = g_slist_prepend (layout_managers,
                                     lm);
  
  return lm->token;
}

void
_wnck_release_desktop_layout_manager (Screen *xscreen,
                                      int     current_token)
{
  GSList *tmp;
  int number;
  LayoutManager *lm;
  
  number = XScreenNumberOfScreen (xscreen);
  
  tmp = layout_managers;
  while (tmp != NULL)
    {
      lm = tmp->data;

      if (number == lm->screen_number)
        {
          if (current_token == lm->token)
            {
              remove_layout_manager (lm);
              return;
            }
        }
      
      tmp = tmp->next;
    }
}

gboolean
_wnck_desktop_layout_manager_process_event (XEvent *xev)
{
  GSList *tmp;
  LayoutManager *lm;

  if (xev->type != SelectionClear)
    return FALSE;
  
  tmp = layout_managers;
  while (tmp != NULL)
    {
      lm = tmp->data;

      if (xev->xany.window == lm->window &&
          xev->xselectionclear.selection == lm->selection_atom)
        {
          remove_layout_manager (lm);
          return TRUE;
        }
      
      tmp = tmp->next;
    }

  return FALSE;
}

/* stock icon code Copyright (C) 2002 Jorn Baayen <jorn@nl.linux.org> */
typedef struct
{
  const char *stock_id;
  const char *resource;
} StockIcon;

void
_wnck_stock_icons_init (void)
{
  GtkIconFactory *factory;
  int i;
  static gboolean done = FALSE;

  StockIcon items[] =
  {
    { WNCK_STOCK_DELETE,   WNCK_RESOURCES "stock_delete.png"   },
    { WNCK_STOCK_MINIMIZE, WNCK_RESOURCES "stock_minimize.png" },
    { WNCK_STOCK_MAXIMIZE, WNCK_RESOURCES "stock_maximize.png" }
  };

  if (done)
    return;

  done = TRUE;
  
  factory = gtk_icon_factory_new ();
  gtk_icon_factory_add_default (factory);

  for (i = 0; i < (gint) G_N_ELEMENTS (items); i++)
    {
      GtkIconSet *icon_set;
      GdkPixbuf *pixbuf;

      pixbuf = gdk_pixbuf_new_from_resource (items[i].resource, NULL);

      icon_set = gtk_icon_set_new_from_pixbuf (pixbuf);
      gtk_icon_factory_add (factory, items[i].stock_id, icon_set);
      gtk_icon_set_unref (icon_set);
		
      g_object_unref (G_OBJECT (pixbuf));
    }

  g_object_unref (G_OBJECT (factory));
}
