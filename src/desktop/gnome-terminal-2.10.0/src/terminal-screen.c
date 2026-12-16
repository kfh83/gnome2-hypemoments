/* object representing one terminal window/tab with settings */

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

/* grab gtk_style_get_font and gdk_x11_get_font_name */
#undef GTK_DISABLE_DEPRECATED
#undef GDK_DISABLE_DEPRECATED
#include <gtk/gtkstyle.h>
#include <gdk/gdkx.h>

#include "terminal-intl.h"
#include "terminal-accels.h"
#include "terminal-window.h"
#include "terminal-widget.h"
#include "terminal-profile.h"
#include "terminal.h"
#include "skey-popup.h"
#include <libgnome/gnome-util.h> /* gnome_util_user_shell */
#include <libgnome/gnome-url.h> /* gnome_url_show */
#include <libgnomevfs/gnome-vfs-utils.h> /* gnome_vfs_make_uri_from_input */
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>

#define MONOSPACE_FONT_DIR "/desktop/gnome/interface"
#define MONOSPACE_FONT_KEY MONOSPACE_FONT_DIR "/monospace_font_name"

struct _TerminalScreenPrivate
{
  GtkWidget *term;
  TerminalWindow *window;
  TerminalProfile *profile; /* may be NULL at times */
  guint profile_changed_id;
  guint profile_forgotten_id;
  int id;
  GtkWidget *popup_menu;
  char *raw_title, *raw_icon_title;
  char *cooked_title, *cooked_icon_title;
  gboolean icon_title_set;
  char *matched_string;
  int matched_flavor;
  char **override_command;
  GtkWidget *title_editor;
  GtkWidget *title_entry;
  char *working_dir;
  int child_pid;
  double font_scale;
  guint recheck_working_dir_idle;
  guint gconf_connection_id;
};

static GList* used_ids = NULL;

enum {
  PROFILE_SET,
  TITLE_CHANGED,
  ICON_TITLE_CHANGED,
  SELECTION_CHANGED,
  ENCODING_CHANGED,
  LAST_SIGNAL
};

enum
{
  FLAVOR_AS_IS = 0,
  FLAVOR_DEFAULT_TO_HTTP,
  FLAVOR_MAILTO,
  FLAVOR_SKEY
};

static void terminal_screen_finalize    (GObject             *object);
static void terminal_screen_update_on_realize (GtkWidget      *widget,
                                               TerminalScreen *screen);
static gboolean terminal_screen_popup_menu         (GtkWidget      *term,
                                                    TerminalScreen *screen);
static gboolean terminal_screen_button_press_event (GtkWidget      *term,
                                                    GdkEventButton *event,
                                                    TerminalScreen *screen);

static void terminal_screen_widget_title_changed      (GtkWidget      *term,
                                                       TerminalScreen *screen);
static void terminal_screen_widget_icon_title_changed (GtkWidget      *term,
                                                       TerminalScreen *screen);

static void terminal_screen_widget_child_died        (GtkWidget      *term,
                                                      TerminalScreen *screen);

static void terminal_screen_widget_selection_changed (GtkWidget      *term,
                                                      TerminalScreen *screen);

static void terminal_screen_widget_encoding_changed  (GtkWidget      *term,
                                                      TerminalScreen *screen);

static void terminal_screen_setup_dnd                (TerminalScreen *screen);

static void reread_profile (TerminalScreen *screen);

static gboolean cook_title  (TerminalScreen *screen, const char *raw_title, char **old_cooked_title);

static void terminal_screen_cook_title      (TerminalScreen *screen);
static void terminal_screen_cook_icon_title (TerminalScreen *screen);

static void queue_recheck_working_dir (TerminalScreen *screen);

static void monospace_font_change_notify (GConfClient *client,
					  guint        cnxn_id,
					  GConfEntry  *entry,
					  gpointer     user_data);



static guint signals[LAST_SIGNAL] = { 0 };

G_DEFINE_TYPE (TerminalScreen, terminal_screen, G_TYPE_OBJECT)


static void
style_set_callback (GtkWidget *widget,
                    GtkStyle  *previous_style,
                    void      *data)
{
  if (GTK_WIDGET_REALIZED (widget))
    terminal_screen_update_on_realize (widget, TERMINAL_SCREEN (data));  
}

static void
connect_monospace_font_change (TerminalScreen *screen)
{
  GError *err;
  GConfClient *conf;
  guint connection_id;

  conf = gconf_client_get_default ();
  
  err = NULL;
  gconf_client_add_dir (conf, MONOSPACE_FONT_DIR,
                        GCONF_CLIENT_PRELOAD_ONELEVEL,
                        &err);

  if (err)
    {
      g_printerr (_("There was an error loading config from %s. (%s)\n"),
                  MONOSPACE_FONT_DIR, err->message);
      g_error_free (err);
    }

  err = NULL;
  connection_id = gconf_client_notify_add (conf,
					   MONOSPACE_FONT_DIR,
					   monospace_font_change_notify,
					   screen, 
					   NULL, &err);

  g_object_unref (conf);
  
  if (err)
    {
      g_printerr (_("There was an error subscribing to notification of monospace font changes. (%s)\n"),
                  err->message);
      g_error_free (err);
    }
  else
    screen->priv->gconf_connection_id = connection_id;
}

static void
terminal_screen_init (TerminalScreen *screen)
{
  screen->priv = g_new0 (TerminalScreenPrivate, 1);

  screen->priv->working_dir = g_get_current_dir ();
  if (screen->priv->working_dir == NULL) /* shouldn't ever happen */
    screen->priv->working_dir = g_strdup (g_get_home_dir ());
  screen->priv->child_pid = -1;

  screen->priv->recheck_working_dir_idle = 0;
  
  screen->priv->term = terminal_widget_new ();

  screen->priv->font_scale = PANGO_SCALE_MEDIUM;
  
  g_object_ref_sink (screen->priv->term);

#define USERCHARS "-A-Za-z0-9"
#define PASSCHARS "-A-Za-z0-9,?;.:/!%$^*&~\"#'"
#define HOSTCHARS "-A-Za-z0-9"
#define SCHEME    "(news|telnet|nntp|file|https?|ftps?|webcal)"
#define USER      "[" USERCHARS "]+(:["PASSCHARS "]+)?"

  terminal_widget_match_add (screen->priv->term,
      "\\b(" SCHEME "://(" USER "@)?)[" HOSTCHARS ".]+(:[0-9]+)?"
      "(/[-A-Za-z0-9_$.+!*(),;:@&=?/~#%]*[^]'.}>) \t\r\n,\\\"])?\\b", FLAVOR_AS_IS);

  terminal_widget_match_add (screen->priv->term,
      "\\b(www|ftp)[" HOSTCHARS "]*\\.[" HOSTCHARS ".]+(:[0-9]+)?"
      "(/[-A-Za-z0-9_$.+!*(),;:@&=?/~#%]*[^]'.}>) \t\r\n,\\\"])?\\b", FLAVOR_DEFAULT_TO_HTTP);

  terminal_widget_match_add (screen->priv->term,       
      "\\b(mailto:)?[a-z0-9][a-z0-9.-]*@[a-z0-9][a-z0-9-]*(\\.[a-z0-9][a-z0-9-]*)+\\b", FLAVOR_MAILTO);
	  
  terminal_widget_match_add (screen->priv->term,
      "\\bnews:[-A-Z\\^_a-z{|}~!\"#$%&'()*+,./0-9;:=?`]+@[" HOSTCHARS ".]+(:[0-9]+)?\\b", FLAVOR_AS_IS);


  terminal_screen_setup_dnd (screen);
  
  g_object_set_data (G_OBJECT (screen->priv->term),
                     "terminal-screen",
                     screen);
  
  g_signal_connect (G_OBJECT (screen->priv->term),
                    "realize",
                    G_CALLBACK (terminal_screen_update_on_realize),
                    screen);

  g_signal_connect (G_OBJECT (screen->priv->term),
                    "style_set",
                    G_CALLBACK (style_set_callback),
                    screen);
  
  g_signal_connect (G_OBJECT (screen->priv->term),
                    "popup_menu",
                    G_CALLBACK (terminal_screen_popup_menu),
                    screen);

  g_signal_connect (G_OBJECT (screen->priv->term),
                    "button_press_event",
                    G_CALLBACK (terminal_screen_button_press_event),
                    screen);

  terminal_widget_connect_title_changed (screen->priv->term,
                                         G_CALLBACK (terminal_screen_widget_title_changed),
                                         screen);

  terminal_widget_connect_icon_title_changed (screen->priv->term,
                                              G_CALLBACK (terminal_screen_widget_icon_title_changed),
                                              screen);

  terminal_widget_connect_child_died (screen->priv->term,
                                      G_CALLBACK (terminal_screen_widget_child_died),
                                      screen);

  terminal_widget_connect_selection_changed (screen->priv->term,
                                             G_CALLBACK (terminal_screen_widget_selection_changed),
                                             screen);

  terminal_widget_connect_encoding_changed (screen->priv->term,
                                            G_CALLBACK (terminal_screen_widget_encoding_changed),
                                            screen);

  connect_monospace_font_change (screen);

  gtk_widget_show (screen->priv->term);
}

static void
terminal_screen_class_init (TerminalScreenClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  
  object_class->finalize = terminal_screen_finalize;
  
  signals[PROFILE_SET] =
    g_signal_new ("profile_set",
                  G_OBJECT_CLASS_TYPE (object_class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (TerminalScreenClass, profile_set),
                  NULL, NULL,
                  g_cclosure_marshal_VOID__VOID,
                  G_TYPE_NONE, 0);

  signals[TITLE_CHANGED] =
    g_signal_new ("title_changed",
                  G_OBJECT_CLASS_TYPE (object_class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (TerminalScreenClass, title_changed),
                  NULL, NULL,
                  g_cclosure_marshal_VOID__VOID,
                  G_TYPE_NONE, 0);
  
  signals[ICON_TITLE_CHANGED] =
    g_signal_new ("icon_title_changed",
                  G_OBJECT_CLASS_TYPE (object_class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (TerminalScreenClass, icon_title_changed),
                  NULL, NULL,
                  g_cclosure_marshal_VOID__VOID,
                  G_TYPE_NONE, 0);

  signals[SELECTION_CHANGED] =
    g_signal_new ("selection_changed",
                  G_OBJECT_CLASS_TYPE (object_class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (TerminalScreenClass, selection_changed),
                  NULL, NULL,
                  g_cclosure_marshal_VOID__VOID,
                  G_TYPE_NONE, 0);  

  signals[ENCODING_CHANGED] =
    g_signal_new ("encoding_changed",
                  G_OBJECT_CLASS_TYPE (object_class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (TerminalScreenClass, encoding_changed),
                  NULL, NULL,
                  g_cclosure_marshal_VOID__VOID,
                  G_TYPE_NONE, 0);  
}

static void
terminal_screen_finalize (GObject *object)
{
  TerminalScreen *screen;
  GConfClient *conf;

  screen = TERMINAL_SCREEN (object);

  conf = gconf_client_get_default ();
  
  if (screen->priv->gconf_connection_id)
    gconf_client_notify_remove (conf, screen->priv->gconf_connection_id);
  
  gconf_client_remove_dir (conf, MONOSPACE_FONT_DIR,
			   NULL);

  g_object_unref (conf);

  used_ids = g_list_remove (used_ids, GINT_TO_POINTER (screen->priv->id));  

  if (screen->priv->title_editor)
    gtk_widget_destroy (screen->priv->title_editor);
  
  terminal_screen_set_profile (screen, NULL);
  
  /* The widget outlives the screen when its container is still taking it down. */
  g_signal_handlers_disconnect_matched (screen->priv->term, G_SIGNAL_MATCH_DATA,
                                        0, 0, NULL, NULL, screen);
  g_object_unref (G_OBJECT (screen->priv->term));

  if (screen->priv->recheck_working_dir_idle)
    g_source_remove (screen->priv->recheck_working_dir_idle);
  
  g_free (screen->priv->raw_title);
  g_free (screen->priv->cooked_title);
  g_free (screen->priv->raw_icon_title);
  g_free (screen->priv->cooked_icon_title);
  g_free (screen->priv->matched_string);
  g_strfreev (screen->priv->override_command);
  g_free (screen->priv->working_dir);
  
  g_free (screen->priv);
  
  G_OBJECT_CLASS (terminal_screen_parent_class)->finalize (object);
}

static int
next_unused_id (void)
{
  /* can't this be changed into a static unsigned long int? These ids are never used anyways...*/
  int i = 0;

  while (g_list_find (used_ids, GINT_TO_POINTER (i)))
    ++i;

  return i;
}

TerminalScreen*
terminal_screen_new (void)
{
  TerminalScreen *screen;

  screen = g_object_new (TERMINAL_TYPE_SCREEN, NULL);
  
  screen->priv->id = next_unused_id ();

  used_ids = g_list_prepend (used_ids, GINT_TO_POINTER (screen->priv->id));
  
  return screen;
}

int
terminal_screen_get_id (TerminalScreen *screen)
{
  return screen->priv->id;
}

TerminalWindow*
terminal_screen_get_window (TerminalScreen *screen)
{
  return screen->priv->window;
}

void
terminal_screen_set_window (TerminalScreen *screen,
                            TerminalWindow *window)
{
  screen->priv->window = window;
}

const char*
terminal_screen_get_title (TerminalScreen *screen)
{
  if (screen->priv->cooked_title == NULL)
    terminal_screen_cook_title (screen);

  /* cooked_title may still be NULL */
  if (screen->priv->cooked_title != NULL)
    return screen->priv->cooked_title;
  else
    return "";
}

const char*
terminal_screen_get_icon_title (TerminalScreen *screen)
{
  if (screen->priv->cooked_icon_title == NULL)
    terminal_screen_cook_icon_title (screen);

  /* cooked_icon_title may still be NULL */
  if (screen->priv->cooked_icon_title != NULL)
    return screen->priv->cooked_icon_title;
  else
    return "";
}

gboolean
terminal_screen_get_icon_title_set (TerminalScreen *screen)
{
  return screen->priv->icon_title_set;
}

static void
reread_profile (TerminalScreen *screen)
{
  TerminalProfile *profile;
  GtkWidget *term;
  TerminalBackgroundType bg_type;
  
  profile = screen->priv->profile;  
  
  if (profile == NULL)
    return;

  term = screen->priv->term;

  terminal_screen_cook_title (screen);
  terminal_screen_cook_icon_title (screen);
  
  if (screen->priv->window)
    {
      /* We need these in line for the set_size in
       * update_on_realize
       */
      terminal_window_update_scrollbar (screen->priv->window, screen);
      terminal_window_update_icon (screen->priv->window);
      terminal_window_update_geometry (screen->priv->window);
    }
  
  if (GTK_WIDGET_REALIZED (screen->priv->term))
    terminal_screen_update_on_realize (term, screen);

  terminal_widget_set_cursor_blinks (term,
                                     terminal_profile_get_cursor_blink (profile));

  terminal_widget_set_audible_bell (term,
                                    !terminal_profile_get_silent_bell (profile));

  terminal_widget_set_word_characters (term,
                                       terminal_profile_get_word_chars (profile));

  terminal_widget_set_scroll_on_keystroke (term,
                                           terminal_profile_get_scroll_on_keystroke (profile));
  
  terminal_widget_set_scroll_on_output (term,
                                        terminal_profile_get_scroll_on_output (profile));

  terminal_widget_set_scrollback_lines (term,
                                        terminal_profile_get_scrollback_lines (profile));

  terminal_widget_skey_match_remove (term);
  if (terminal_profile_get_use_skey (profile))
    terminal_widget_skey_match_add (term,
                                    "s/key [0-9]* [-A-Za-z0-9]*", FLAVOR_SKEY);

  bg_type = terminal_profile_get_background_type (profile);
  
  if (bg_type == TERMINAL_BACKGROUND_IMAGE)
    {
      terminal_widget_set_background_image_file (term,
                                                 terminal_profile_get_background_image_file (profile));
      terminal_widget_set_background_scrolls (term,
                                              terminal_profile_get_scroll_background (profile));
    }
  else
    {
      terminal_widget_set_background_image_file (term, NULL);
      terminal_widget_set_background_scrolls (term, FALSE);
    }

  if (bg_type == TERMINAL_BACKGROUND_IMAGE ||
      bg_type == TERMINAL_BACKGROUND_TRANSPARENT)
    terminal_widget_set_background_darkness (term,
                                             terminal_profile_get_background_darkness (profile));
  else
    terminal_widget_set_background_darkness (term, 0.0); /* normal color */
  
  terminal_widget_set_background_transparent (term,
                                              bg_type == TERMINAL_BACKGROUND_TRANSPARENT);

  terminal_widget_set_backspace_binding (term,
                                         terminal_profile_get_backspace_binding (profile));
  
  terminal_widget_set_delete_binding (term,
                                      terminal_profile_get_delete_binding (profile));
}

/**
 * cook_title:
 * @screen:
 * @raw_title: main ingredient
 * @old_cooked_title: pointer of the current cooked_title
 * 
 * Cook title according to the profile of @screen. If the result is different from
 * <literal>*old_cooked_title</literal>, store it there.
 * Returns: %TRUE or %FALSE according to whether the cooked_title was changed.
 */

static gboolean
cook_title  (TerminalScreen *screen, const char *raw_title, char **old_cooked_title)
{
  TerminalTitleMode mode;
  const char *profile_title;
  char *new_cooked_title = NULL;

  g_return_val_if_fail (old_cooked_title != NULL, FALSE);

  if (screen->priv->profile)
    {
      mode = terminal_profile_get_title_mode (screen->priv->profile);
      profile_title = terminal_profile_get_title (screen->priv->profile);
    }
  else
    {
      mode = TERMINAL_TITLE_REPLACE;
      profile_title = "";
    }

  switch (mode)
    {
    case TERMINAL_TITLE_AFTER:
      new_cooked_title =
        g_strconcat (profile_title,
                     (raw_title && *raw_title) ? " - " : "",
                     raw_title,
                     NULL);
      break;
    case TERMINAL_TITLE_BEFORE:
      new_cooked_title =
        g_strconcat (raw_title ? raw_title : "",
                     (raw_title && *raw_title) ? " - " : "",
                     profile_title,
                     NULL);
      break;
    case TERMINAL_TITLE_REPLACE:
      if (raw_title)
        new_cooked_title = g_strdup (raw_title);
      else
        new_cooked_title = g_strdup (profile_title);
      break;
    case TERMINAL_TITLE_IGNORE:
      new_cooked_title = g_strdup (profile_title);
      break;
    /* no default so we get missing cases statically */
    }

  if (*old_cooked_title == NULL || strcmp (new_cooked_title, *old_cooked_title) != 0)
    {
      g_free (*old_cooked_title);
      *old_cooked_title = new_cooked_title;
      return TRUE;
    }
  else
    {
      g_free (new_cooked_title);
      return FALSE;
    }
}

static void 
terminal_screen_cook_title (TerminalScreen *screen)
{
  if (cook_title (screen, screen->priv->raw_title, &screen->priv->cooked_title))
    g_signal_emit (G_OBJECT (screen), signals[TITLE_CHANGED], 0);
}

static void 
terminal_screen_cook_icon_title (TerminalScreen *screen)
{
  if (cook_title (screen, screen->priv->raw_icon_title, &screen->priv->cooked_icon_title))
    g_signal_emit (G_OBJECT (screen), signals[ICON_TITLE_CHANGED], 0);
}

static void
profile_changed_callback (TerminalProfile           *profile,
                          const TerminalSettingMask *mask,
                          TerminalScreen            *screen)
{
  reread_profile (screen);
}

static void
update_color_scheme (TerminalScreen *screen)
{
  GdkColor fg, bg;
  GdkColor palette[TERMINAL_PALETTE_SIZE];
  
  if (screen->priv->term == NULL ||
      !GTK_WIDGET_REALIZED (screen->priv->term))
    return;

  terminal_profile_get_palette (screen->priv->profile,
                                palette);

  if (terminal_profile_get_use_theme_colors (screen->priv->profile))
    {
      fg = screen->priv->term->style->text[GTK_STATE_NORMAL];
      bg = screen->priv->term->style->base[GTK_STATE_NORMAL];
    }
  else
    {
      terminal_profile_get_color_scheme (screen->priv->profile,
                                         &fg, &bg);
    }

  terminal_widget_set_colors (screen->priv->term,
                              &fg, &bg, palette);
}

/* Note this can be called on style_set, on prefs changing,
 * and on setting the font scale factor
 */
static void
monospace_font_change_notify (GConfClient *client,
			      guint        cnxn_id,
			      GConfEntry  *entry,
			      gpointer     user_data)
{
  TerminalScreen *screen = TERMINAL_SCREEN (user_data);
  GtkWidget *widget = screen->priv->term;
  
  if (strcmp (entry->key, MONOSPACE_FONT_KEY) == 0 &&
      GTK_WIDGET_REALIZED (widget))
    terminal_screen_update_on_realize (widget, screen);
}

static PangoFontDescription *
get_system_monospace_font (void)
{
  GConfClient *conf;
  char *name;
  PangoFontDescription *desc = NULL;

  conf = gconf_client_get_default ();
  name = gconf_client_get_string (conf, MONOSPACE_FONT_KEY, NULL);
  g_object_unref (conf);

  if (name)
    {
      desc = pango_font_description_from_string (name);
      g_free (name);
    }
  
  if (!desc)
    desc = pango_font_description_from_string ("Monospace 10");

  return desc;
}

static void
terminal_screen_update_on_realize (GtkWidget      *term,
                                   TerminalScreen *screen)
{
  TerminalProfile *profile;
  PangoFontDescription *desc;
  
  profile = screen->priv->profile;
  
  update_color_scheme (screen);

  if (terminal_profile_get_use_system_font (profile))
    desc = get_system_monospace_font ();
  else
    desc = pango_font_description_copy (terminal_profile_get_font (profile));

  pango_font_description_set_size (desc,
                                   screen->priv->font_scale *
                                   pango_font_description_get_size (desc));

  terminal_widget_set_pango_font (term, desc);

  pango_font_description_free (desc);
  
  terminal_widget_set_allow_bold (term,
                                  terminal_profile_get_allow_bold (profile));

  terminal_window_set_size (screen->priv->window, screen, TRUE);
}

static void
profile_forgotten_callback (TerminalProfile *profile,
                            TerminalScreen  *screen)
{
  TerminalProfile *new_profile;

  /* Revert to the new term profile if any */
  new_profile = terminal_profile_get_for_new_term (NULL);

  if (new_profile)
    terminal_screen_set_profile (screen, new_profile);
  else
    g_assert_not_reached (); /* FIXME ? */
}

void
terminal_screen_set_profile (TerminalScreen *screen,
                             TerminalProfile *profile)
{
  if (profile == screen->priv->profile)
    return;
  
  if (screen->priv->profile_changed_id)
    {
      g_signal_handler_disconnect (G_OBJECT (screen->priv->profile),
                                   screen->priv->profile_changed_id);
      screen->priv->profile_changed_id = 0;
    }

  if (screen->priv->profile_forgotten_id)
    {
      g_signal_handler_disconnect (G_OBJECT (screen->priv->profile),
                                   screen->priv->profile_forgotten_id);
      screen->priv->profile_forgotten_id = 0;
    }
  
  if (profile)
    {
      g_object_ref (G_OBJECT (profile));
      screen->priv->profile_changed_id =
        g_signal_connect (G_OBJECT (profile),
                          "changed",
                          G_CALLBACK (profile_changed_callback),
                          screen);
      screen->priv->profile_forgotten_id =
        g_signal_connect (G_OBJECT (profile),
                          "forgotten",
                          G_CALLBACK (profile_forgotten_callback),
                          screen);
    }

#if 0
  g_print ("Switching profile from '%s' to '%s'\n",
           screen->priv->profile ?
           terminal_profile_get_visible_name (screen->priv->profile) : "none",
           profile ? terminal_profile_get_visible_name (profile) : "none");
#endif
  
  if (screen->priv->profile)
    {
      g_object_unref (G_OBJECT (screen->priv->profile));
    }

  screen->priv->profile = profile;

  reread_profile (screen);

  if (screen->priv->profile)
    g_signal_emit (G_OBJECT (screen), signals[PROFILE_SET], 0);
}

TerminalProfile*
terminal_screen_get_profile (TerminalScreen *screen)
{
  return screen->priv->profile;
}

void
terminal_screen_set_override_command (TerminalScreen *screen,
                                      char          **argv)
{
  g_return_if_fail (TERMINAL_IS_SCREEN (screen));

  g_strfreev (screen->priv->override_command);
  screen->priv->override_command = g_strdupv (argv);
}

const char**
terminal_screen_get_override_command (TerminalScreen *screen)
{
  g_return_val_if_fail (TERMINAL_IS_SCREEN (screen), NULL);

  return (const char**) screen->priv->override_command;
}


GtkWidget*
terminal_screen_get_widget (TerminalScreen *screen)
{
  return screen->priv->term;
}

static void
show_command_error_dialog (TerminalScreen *screen,
                           GError         *error)
{
  g_return_if_fail (error != NULL);
  
  terminal_util_show_error_dialog ((GtkWindow*) gtk_widget_get_ancestor (screen->priv->term, GTK_TYPE_WINDOW), NULL,
                                   _("There was a problem with the command for this terminal: %s"), error->message);
}

static gboolean
get_child_command (TerminalScreen *screen,
                   char          **file_p,
                   char         ***argv_p,
                   GError        **err)
{
  /* code from gnome-terminal */
  TerminalProfile *profile;
  char  *file;
  char **argv;

  profile = screen->priv->profile;

  file = NULL;
  argv = NULL;
  
  if (file_p)
    *file_p = NULL;
  if (argv_p)
    *argv_p = NULL;

  if (screen->priv->override_command)
    {
      file = g_strdup (screen->priv->override_command[0]);
      argv = g_strdupv (screen->priv->override_command);
    }
  else if (terminal_profile_get_use_custom_command (profile))
    {
      if (!g_shell_parse_argv (terminal_profile_get_custom_command (profile),
                               NULL, &argv,
                               err))
        return FALSE;

      file = g_strdup (argv[0]);
    }
  else
    {
      const char *only_name;
      char *shell;

      shell = gnome_util_user_shell ();

      file = g_strdup (shell);
      
      only_name = strrchr (shell, '/');
      if (only_name != NULL)
        only_name++;
      else
        only_name = shell;

      argv = g_new (char*, 2);

      if (terminal_profile_get_login_shell (profile))
        argv[0] = g_strconcat ("-", only_name, NULL);
      else
        argv[0] = g_strdup (only_name);

      argv[1] = NULL;

      g_free (shell);
    }

  if (file_p)
    *file_p = file;
  else
    g_free (file);

  if (argv_p)
    *argv_p = argv;
  else
    g_strfreev (argv);

  return TRUE;
}

extern char **environ;

static char**
get_child_environment (GtkWidget      *term,
                       TerminalScreen *screen)
{
  /* code from gnome-terminal, sort of. */
  char **p;
  int i;
  char **retval;
#define EXTRA_ENV_VARS 7

  /* count env vars that are set */
  for (p = environ; *p; p++)
    ;
  
  i = p - environ;
  retval = g_new (char *, i + 1 + EXTRA_ENV_VARS);

  for (i = 0, p = environ; *p; p++)
    {
      /* Strip all these out, we'll replace some of them */
      if ((strncmp (*p, "COLUMNS=", 8) == 0) ||
          (strncmp (*p, "LINES=", 6) == 0)   ||
          (strncmp (*p, "WINDOWID=", 9) == 0) ||
          (strncmp (*p, "TERM=", 5) == 0)    ||
          (strncmp (*p, "GNOME_DESKTOP_ICON=", 19) == 0) ||
          (strncmp (*p, "COLORTERM=", 10) == 0) ||
	  (strncmp ( *p, "DISPLAY=", 8) == 0))
        {
          /* nothing: do not copy */
        }
      else
        {
          retval[i] = g_strdup (*p);
          ++i;
        }
    }

  retval[i] = g_strdup ("COLORTERM=truecolor");
  ++i;
  retval[i] = g_strdup ("TERM=xterm-256color");
  ++i;
  retval[i] = g_strdup_printf ("WINDOWID=%ld",
                               GDK_WINDOW_XWINDOW (term->window));
  ++i;
  retval[i] = g_strdup_printf ("DISPLAY=%s", 
			       gdk_display_get_name(gtk_widget_get_display(term)));
  ++i;
  
  retval[i] = NULL;
  
  return retval;
}

void
terminal_screen_launch_child (TerminalScreen *screen)
{
  TerminalProfile *profile;
  char **env;
  char  *path;
  char **argv;
  GError *err;
  
  profile = screen->priv->profile;

  err = NULL;
  if (!get_child_command (screen, &path, &argv, &err))
    {
      show_command_error_dialog (screen, err);
      g_error_free (err);
      return;
    }
  
  env = get_child_environment (screen->priv->term, screen);  

  err = NULL;
  if (!terminal_widget_fork_command (screen->priv->term,
                                     terminal_profile_get_login_shell (profile),
                                     terminal_profile_get_update_records (profile),
                                     path,
                                     argv,
                                     env,
                                     terminal_screen_get_working_dir (screen),
                                     &screen->priv->child_pid,
                                     &err))
    {

      terminal_util_show_error_dialog ((GtkWindow*) gtk_widget_get_ancestor (screen->priv->term, GTK_TYPE_WINDOW), NULL,
                                       "%s", err->message);
      g_error_free (err);
    }
  
  g_free (path);
  g_strfreev (argv);
  g_strfreev (env);
}

void
terminal_screen_close (TerminalScreen *screen)
{
  g_return_if_fail (screen->priv->window);

  terminal_window_remove_screen (screen->priv->window, screen);
  /* screen should be finalized here, do not touch it past this point */
}

gboolean
terminal_screen_get_text_selected (TerminalScreen *screen)
{
  if (GTK_WIDGET_REALIZED (screen->priv->term))
    return terminal_widget_get_has_selection (screen->priv->term);
  else
    return FALSE;
}

static void
new_window_callback (GtkWidget      *menu_item,
                     TerminalScreen *screen)
{
  char *name;
  const char *dir;

  name = gdk_screen_make_display_name (gtk_widget_get_screen (menu_item));
  dir = terminal_screen_get_working_dir (screen);
  
  terminal_app_new_terminal (terminal_app_get (),
                             terminal_profile_get_for_new_term (screen->priv->profile),
                             NULL,
                             FALSE, FALSE, FALSE,
                             NULL, NULL, NULL, dir, NULL, 1.0,
                             NULL, name, -1);

  g_free (name);
}

static void
new_tab_callback (GtkWidget      *menu_item,
                  TerminalScreen *screen)
{
  const char *dir;

  dir = terminal_screen_get_working_dir (screen);

  terminal_app_new_terminal (terminal_app_get (),
                             terminal_profile_get_for_new_term (screen->priv->profile),
                             screen->priv->window,
                             FALSE, FALSE, FALSE,
                             NULL, NULL, NULL, dir, NULL, 1.0,
                             NULL, NULL, -1);
}

static void
close_tab_callback (GtkWidget      *menuitem,
                    TerminalScreen *screen)
{
  terminal_screen_close (screen);
}

static void
copy_callback (GtkWidget      *menu_item,
               TerminalScreen *screen)
{
  terminal_widget_copy_clipboard (screen->priv->term);
}

static void
paste_callback (GtkWidget      *menu_item,
                TerminalScreen *screen)
{
  terminal_widget_paste_clipboard (screen->priv->term);
}

static void
configuration_callback (GtkWidget      *menu_item,
                        TerminalScreen *screen)
{
  g_return_if_fail (screen->priv->profile);
  
  terminal_app_edit_profile (terminal_app_get (),
                             screen->priv->profile, 
                             GTK_WINDOW (screen->priv->window));
}

static void
choose_profile_callback (GtkWidget      *menu_item,
                         TerminalScreen *screen)
{
  TerminalProfile *profile;

  if (!gtk_check_menu_item_get_active (GTK_CHECK_MENU_ITEM (menu_item)))
    return;
  
  profile = g_object_get_data (G_OBJECT (menu_item),
                               "profile");

  g_assert (profile);

  if (!terminal_profile_get_forgotten (profile))
    {
      terminal_screen_set_profile (screen, profile);
    }
}

static void
show_menubar_callback (GtkWidget      *menu_item,
                       TerminalScreen *screen)
{
  if (terminal_window_get_menubar_visible (screen->priv->window))
    terminal_window_set_menubar_visible (screen->priv->window,
                                         FALSE);
  else
    terminal_window_set_menubar_visible (screen->priv->window,
                                         TRUE);
}

static void
open_url (TerminalScreen *screen,
          const char     *orig_url,
          int             flavor)
{
  GError *err;
  char *url;
  
  g_return_if_fail (orig_url != NULL);

  /* this is to handle gnome_url_show reentrancy */
  g_object_ref (G_OBJECT (screen));
  
  switch (flavor)
    {
    case FLAVOR_DEFAULT_TO_HTTP:
      url = g_strdup_printf ("http://%s", orig_url);
      break;
    case FLAVOR_MAILTO:
      if (strncmp ("mailto:", orig_url, 7) != 0)
        {
          url = g_strdup_printf ("mailto:%s", orig_url);
        }
      else
        {
          url = g_strdup (orig_url);
        }
      break;
    case FLAVOR_AS_IS:
    case FLAVOR_SKEY:
      url = g_strdup (orig_url);
      break;
    default:
      url = NULL;
      g_assert_not_reached ();
    }

  err = NULL;
  gnome_url_show (url, &err);

  if (err)
    {
      GtkWidget *window;

      if (screen->priv->term)
        window = gtk_widget_get_ancestor (screen->priv->term,
                                          GTK_TYPE_WINDOW);
      else
        window = NULL;
      
      terminal_util_show_error_dialog (window ? GTK_WINDOW (window) : NULL, NULL,
                                       _("Could not open the address \"%s\":\n%s"),
                                       url, err->message);
      
      g_error_free (err);
    }

  g_free (url);
  g_object_unref (G_OBJECT (screen));
}

static void
open_url_callback (GtkWidget      *menu_item,
                   TerminalScreen *screen)
{
  if (screen->priv->matched_string)
    {
      open_url (screen, screen->priv->matched_string, screen->priv->matched_flavor);
      g_free (screen->priv->matched_string);
      screen->priv->matched_string = NULL;
    }
}

static void
copy_url_callback (GtkWidget      *menu_item,
                   TerminalScreen *screen)
{
  if (screen->priv->matched_string)
    {
      GdkDisplay *display;
      GtkClipboard *clipboard;

      display = gtk_widget_get_display (GTK_WIDGET (screen->priv->window));
      clipboard = gtk_clipboard_get_for_display (display, GDK_NONE);
      gtk_clipboard_set_text (clipboard, screen->priv->matched_string, -1);
      g_free (screen->priv->matched_string);
      screen->priv->matched_string = NULL;
    }
}


static void
popup_menu_detach (GtkWidget *attach_widget,
		   GtkMenu   *menu)
{
  TerminalScreen *screen;

  screen = g_object_get_data (G_OBJECT (attach_widget), "terminal-screen");

  g_assert (screen);

  screen->priv->popup_menu = NULL;
}

static GtkWidget*
append_menuitem (GtkWidget  *menu,
                 const char *text,
                 GCallback   callback,
                 gpointer    data)
{
  GtkWidget *menu_item;
  
  menu_item = gtk_menu_item_new_with_mnemonic (text);
  gtk_widget_show (menu_item);
  gtk_menu_shell_append (GTK_MENU_SHELL (menu),
                         menu_item);

  g_signal_connect (G_OBJECT (menu_item),
                    "activate",
                    callback, data);

  return menu_item;
}

static GtkWidget*
append_stock_menuitem (GtkWidget  *menu,
                       const char *text,
                       GCallback   callback,
                       gpointer    data)
{
  GtkWidget *menu_item;
  GtkWidget *image;
  GConfClient *client;
  GError *error;
  gboolean use_image;

  
  menu_item = gtk_image_menu_item_new_from_stock (text, NULL);
  image = gtk_image_menu_item_get_image (GTK_IMAGE_MENU_ITEM (menu_item));

  client = gconf_client_get_default ();
  error = NULL;

  use_image = gconf_client_get_bool (client,
                                     "/desktop/gnome/interface/menus_have_icons",
                                      &error);
  if (error)
    {
      g_printerr (_("There was an error loading config value for whether to use image in menus. (%s)\n"),error->message);
      g_error_free (error);
    }
  else
    {
      if (use_image)
        gtk_widget_show (image);
      else
        gtk_widget_hide (image);
    }
  g_object_unref (client);

  gtk_widget_show (menu_item);
  gtk_menu_shell_append (GTK_MENU_SHELL (menu),
                         menu_item);

  if (callback)
    g_signal_connect (G_OBJECT (menu_item),
                      "activate",
                      callback, data);

  return menu_item;
}

static GtkWidget*
append_check_menuitem (GtkWidget  *menu,
                       const char *text,
                       gboolean    active,
                       GCallback   callback,
                       gpointer    data)
{
  GtkWidget *menu_item;
  
  menu_item = gtk_check_menu_item_new_with_mnemonic (text);
  gtk_widget_show (menu_item);
  gtk_menu_shell_append (GTK_MENU_SHELL (menu), menu_item);
  gtk_check_menu_item_set_active (GTK_CHECK_MENU_ITEM (menu_item), active);

  g_signal_connect (G_OBJECT (menu_item), "toggled", callback, data);

  return menu_item;
}

typedef struct 
{
  TerminalScreen *screen;
  gint button;
  guint time;
} PopupInfo;

static gboolean
clipboard_targets_have_text (GdkAtom *targets, gint n_targets)
{
  gint i;
  GdkAtom utf8_mime, plain_mime;

  if (targets == NULL || n_targets <= 0)
    return FALSE;

  if (gtk_targets_include_text (targets, n_targets))
    return TRUE;

  utf8_mime = gdk_atom_intern_static_string ("text/plain;charset=utf-8");
  plain_mime = gdk_atom_intern_static_string ("text/plain");
  for (i = 0; i < n_targets; i++)
    {
      if (targets[i] == utf8_mime || targets[i] == plain_mime)
        return TRUE;
    }
  return FALSE;
}

static void
popup_clipboard_targets_callback (GtkClipboard *clipboard,
                                  GdkAtom      *targets,
                                  gint          n_targets,
                                  gpointer      user_data)
{
  PopupInfo *info = user_data;
  gboolean can_paste = clipboard_targets_have_text (targets, n_targets);
  TerminalScreen *screen;
  GtkWidget *profile_menu;
  GtkWidget *im_menu;
  GtkWidget *menu_item;
  GList *profiles;
  GList *tmp;
  GSList *group;
  gboolean has_tabs;
  
  screen = info->screen;

  if (!GTK_WIDGET_REALIZED (screen->priv->term)) 
    {
      goto cleanup;
    }

  if (screen->priv->popup_menu)
    {
      gtk_widget_destroy (screen->priv->popup_menu);
    }

  screen->priv->popup_menu = gtk_menu_new ();
  gtk_menu_set_accel_group (GTK_MENU (screen->priv->popup_menu),
                            terminal_accels_get_group_for_widget (screen->priv->popup_menu));
  
  gtk_menu_attach_to_widget (GTK_MENU (screen->priv->popup_menu),
                             GTK_WIDGET (screen->priv->term),
                             popup_menu_detach);

  if (screen->priv->matched_string != NULL) 
    {
      menu_item = append_menuitem (screen->priv->popup_menu,
                                   _("_Open Link"),
                                   G_CALLBACK (open_url_callback),
                                   screen);
      
      menu_item = append_menuitem (screen->priv->popup_menu,
                                   _("_Copy Link Address"),
                                   G_CALLBACK (copy_url_callback),
                                   screen);
  
      menu_item = gtk_separator_menu_item_new ();
      gtk_widget_show (menu_item);
      gtk_menu_shell_append (GTK_MENU_SHELL (screen->priv->popup_menu), menu_item);
    }
 
  menu_item = append_menuitem (screen->priv->popup_menu,
                               _("Open _Terminal"),
                               G_CALLBACK (new_window_callback),
                               screen);
  
  menu_item = append_menuitem (screen->priv->popup_menu,
                               _("Open Ta_b"),
                               G_CALLBACK (new_tab_callback),
                               screen);

  menu_item = gtk_separator_menu_item_new ();
  gtk_widget_show (menu_item);
  gtk_menu_shell_append (GTK_MENU_SHELL (screen->priv->popup_menu), menu_item);

  has_tabs = terminal_window_get_screen_count (terminal_screen_get_window (screen)) > 1;
  menu_item = append_menuitem (screen->priv->popup_menu,
                               has_tabs ? _("C_lose Tab") : _("_Close Window"),
                               has_tabs ? G_CALLBACK (close_tab_callback) : G_CALLBACK (close_tab_callback),
                               screen);

  menu_item = gtk_separator_menu_item_new ();
  gtk_widget_show (menu_item);
  gtk_menu_shell_append (GTK_MENU_SHELL (screen->priv->popup_menu), menu_item);

  menu_item = append_stock_menuitem (screen->priv->popup_menu,
                                     GTK_STOCK_COPY,
                                     G_CALLBACK (copy_callback),
                                     screen);
  gtk_widget_set_sensitive (menu_item, terminal_screen_get_text_selected (screen));

  menu_item = append_stock_menuitem (screen->priv->popup_menu,
                                     GTK_STOCK_PASTE,
                                     G_CALLBACK (paste_callback),
                                     screen);
  gtk_widget_set_sensitive (menu_item, can_paste);
  
  menu_item = gtk_separator_menu_item_new ();
  gtk_widget_show (menu_item);
  gtk_menu_shell_append (GTK_MENU_SHELL (screen->priv->popup_menu), menu_item);

  profile_menu = gtk_menu_new ();
  menu_item = gtk_menu_item_new_with_mnemonic (_("Change P_rofile"));

  gtk_menu_item_set_submenu (GTK_MENU_ITEM (menu_item), profile_menu);

  gtk_widget_show (profile_menu);
  gtk_widget_show (menu_item);
  
  gtk_menu_shell_append (GTK_MENU_SHELL (screen->priv->popup_menu), menu_item);

  group = NULL;
  profiles = terminal_profile_get_list ();
  for (tmp = profiles; tmp != NULL; tmp = tmp->next)
    {
      TerminalProfile *profile;
      
      profile = tmp->data;
      
      /* Profiles can go away while the menu is up. */
      g_object_ref (G_OBJECT (profile));

      menu_item = gtk_radio_menu_item_new_with_label (group, terminal_profile_get_visible_name (profile));
      group = gtk_radio_menu_item_get_group (GTK_RADIO_MENU_ITEM (menu_item));
      gtk_widget_show (menu_item);
      gtk_menu_shell_append (GTK_MENU_SHELL (profile_menu), menu_item);

      if (profile == screen->priv->profile)
        {
          gtk_check_menu_item_set_active (GTK_CHECK_MENU_ITEM (menu_item), TRUE);
        }
      
      g_signal_connect (G_OBJECT (menu_item), "toggled", G_CALLBACK (choose_profile_callback), screen);
      g_object_set_data_full (G_OBJECT (menu_item), "profile", profile, (GDestroyNotify) g_object_unref);
    }
  g_list_free (profiles);

  append_menuitem (screen->priv->popup_menu,
		   _("_Edit Current Profile..."),
		   G_CALLBACK (configuration_callback),
		   screen);

  menu_item = append_check_menuitem (screen->priv->popup_menu, 
                                     _("Show _Menubar"), 
                                     terminal_window_get_menubar_visible (screen->priv->window),
                                     G_CALLBACK (show_menubar_callback),
                                     screen);
 
  menu_item = gtk_separator_menu_item_new ();
  gtk_widget_show (menu_item);
  gtk_menu_shell_append (GTK_MENU_SHELL (screen->priv->popup_menu), menu_item);

  im_menu = gtk_menu_new ();
  menu_item = gtk_menu_item_new_with_mnemonic (_("_Input Methods"));
  gtk_menu_item_set_submenu (GTK_MENU_ITEM (menu_item), im_menu);
  terminal_widget_im_append_menuitems (screen->priv->term, GTK_MENU_SHELL (im_menu));
  gtk_widget_show (im_menu);
  gtk_widget_show (menu_item);
  gtk_menu_shell_append (GTK_MENU_SHELL (screen->priv->popup_menu), menu_item);
 
  gtk_menu_popup (GTK_MENU (screen->priv->popup_menu),
                  NULL, NULL,
                  NULL, NULL, 
                  info->button,
                  info->time);

cleanup:
  g_object_unref (G_OBJECT (info->screen));
  g_free (info);
}

static void
terminal_screen_do_popup (TerminalScreen *screen,
                          GdkEventButton *event)
{
  PopupInfo *info;
  GtkClipboard *clip;

  info = g_new (PopupInfo, 1);

  info->screen = g_object_ref (screen);

  if (event != NULL)
    {
      info->button = event->button;
      info->time = event->time;
    }
  else
    {
      info->button = 0;
      info->time = gtk_get_current_event_time ();
    }

  clip = gtk_clipboard_get_for_display (gtk_widget_get_display (screen->priv->term), GDK_SELECTION_CLIPBOARD);
  gtk_clipboard_request_targets (clip, popup_clipboard_targets_callback, info);
}

static gboolean
terminal_screen_popup_menu (GtkWidget      *term,
                            TerminalScreen *screen)
{
  terminal_screen_do_popup (screen, NULL);
  return TRUE;
}

static gboolean
terminal_screen_button_press_event (GtkWidget      *widget,
                                    GdkEventButton *event,
                                    TerminalScreen *screen)
{
  GtkWidget *term;
  int char_width, char_height;
  gboolean dingus_button;
  
  term = screen->priv->term;

  terminal_widget_get_cell_size (term, &char_width, &char_height);
  
  g_free (screen->priv->matched_string);
  screen->priv->matched_string =
    terminal_widget_check_match (term,
                                 event->x / char_width,
                                 event->y / char_height,
                                 &screen->priv->matched_flavor);
  dingus_button = ((event->button == 1) || (event->button == 2));

  if (dingus_button &&
      (event->state & GDK_CONTROL_MASK) &&
      terminal_profile_get_use_skey (screen->priv->profile))
    {
      gchar *skey_match;

      skey_match = terminal_widget_skey_check_match (term,
						     event->x / char_width,
						     event->y / char_height,
                                                     NULL);
      if (skey_match != NULL)
	{
	  terminal_skey_do_popup (screen, GTK_WINDOW (terminal_screen_get_window (screen)), skey_match);
	  g_free (skey_match);

	  return TRUE;
	}
    }

  if (dingus_button &&
      (event->state & GDK_CONTROL_MASK) &&
      (screen->priv->matched_string != NULL))
    {
      gtk_widget_grab_focus (widget);
      
      open_url (screen, screen->priv->matched_string, screen->priv->matched_flavor);
      g_free (screen->priv->matched_string);
      screen->priv->matched_string = NULL;
      return TRUE; /* don't do anything else such as select with the click */
    }
      
  if ((event->button == 3) &&
      !(event->state & (GDK_SHIFT_MASK | GDK_CONTROL_MASK | GDK_MOD1_MASK)))
    {
      terminal_screen_do_popup (screen, event);
      return TRUE;
    }

  /* default behavior is to let the terminal widget deal with it */
  return FALSE;
}

void
terminal_screen_set_dynamic_title (TerminalScreen *screen,
                                   const char     *title)
{
  g_return_if_fail (TERMINAL_IS_SCREEN (screen));
  
  if (screen->priv->raw_title && title &&
      strcmp (screen->priv->raw_title, title) == 0)
    return;

  g_free (screen->priv->raw_title);
  screen->priv->raw_title = g_strdup (title);
  terminal_screen_cook_title (screen);

  if (screen->priv->title_entry &&
      screen->priv->raw_title)
    {
      char *text;
      
      text = gtk_editable_get_chars (GTK_EDITABLE (screen->priv->title_entry),
                                     0, -1);

      if (strcmp (text, screen->priv->raw_title) != 0)
        gtk_entry_set_text (GTK_ENTRY (screen->priv->title_entry),
                            screen->priv->raw_title);
      
      g_free (text);
    }
}

void
terminal_screen_set_dynamic_icon_title (TerminalScreen *screen,
                                        const char     *icon_title)
{
  g_return_if_fail (TERMINAL_IS_SCREEN (screen));
  
  if (screen->priv->icon_title_set && screen->priv->raw_icon_title && icon_title &&
      strcmp (screen->priv->raw_icon_title, icon_title) == 0)
    return;

  g_free (screen->priv->raw_icon_title);
  screen->priv->raw_icon_title = g_strdup (icon_title);
  screen->priv->icon_title_set = TRUE;
  terminal_screen_cook_icon_title (screen);
}

const char*
terminal_screen_get_dynamic_title (TerminalScreen *screen)
{
  g_return_val_if_fail (TERMINAL_IS_SCREEN (screen), NULL);
  
  return screen->priv->raw_title;
}

const char*
terminal_screen_get_dynamic_icon_title (TerminalScreen *screen)
{
  g_return_val_if_fail (TERMINAL_IS_SCREEN (screen), NULL);
  
  return screen->priv->raw_icon_title;
}

void
terminal_screen_set_working_dir (TerminalScreen *screen,
                                 const char     *dirname)
{
  g_return_if_fail (TERMINAL_IS_SCREEN (screen));  

  g_free (screen->priv->working_dir);
  screen->priv->working_dir = g_strdup (dirname);
}

const char*
terminal_screen_get_working_dir (TerminalScreen *screen)
{
  g_return_val_if_fail (TERMINAL_IS_SCREEN (screen), NULL);

  /* Try to update the working dir using various OS-specific mechanisms */
  if (screen->priv->child_pid >= 0)
    {
      char *file;
      char buf[PATH_MAX+1];
      int len;

      /* readlink (/proc/pid/cwd) will work on Linux */
      file = g_strdup_printf ("/proc/%d/cwd", screen->priv->child_pid);

      /* Silently ignore failure here, since we may not be on Linux */
      len = readlink (file, buf, sizeof (buf) - 1);

      if (len > 0 && buf[0] == '/')
        {
          buf[len] = '\0';
          
          g_free (screen->priv->working_dir);
          screen->priv->working_dir = g_strdup (buf);
        }
      else if (len == 0)
        {
          /* On Solaris, readlink returns an empty string, but the
           * link can be used as a directory, including as a target
           * of chdir().
           */
          char *cwd;

          cwd = g_get_current_dir ();
          if (cwd != NULL)
            {
              if (chdir (file) == 0)
                {
                  g_free (screen->priv->working_dir);
                  screen->priv->working_dir = g_get_current_dir ();
                  if (chdir (cwd) != 0)
                    g_warning ("[!] Could not return to the folder %s", cwd);
                }
              g_free (cwd);
            }
        }
      
      g_free (file);
    }
  
  return screen->priv->working_dir;
}

static gboolean
recheck_dir (void *data)
{
  TerminalScreen *screen = data;

  screen->priv->recheck_working_dir_idle = 0;
  
  /* called just for side effect */
  terminal_screen_get_working_dir (screen);

  /* remove idle */
  return FALSE;
}

static void
queue_recheck_working_dir (TerminalScreen *screen)
{
  if (screen->priv->recheck_working_dir_idle == 0)
    {
      screen->priv->recheck_working_dir_idle =
        g_idle_add_full (G_PRIORITY_LOW + 50,
                         recheck_dir,
                         screen,
                         NULL);
    }
}


void
terminal_screen_set_font_scale (TerminalScreen *screen,
                                double          factor)
{
  g_return_if_fail (TERMINAL_IS_SCREEN (screen));

  if (factor < TERMINAL_SCALE_MINIMUM)
    factor = TERMINAL_SCALE_MINIMUM;
  if (factor > TERMINAL_SCALE_MAXIMUM)
    factor = TERMINAL_SCALE_MAXIMUM;
  
  screen->priv->font_scale = factor;
  
  if (screen->priv->term &&
      GTK_WIDGET_REALIZED (screen->priv->term))
    {
      /* Update the font */
      terminal_screen_update_on_realize (screen->priv->term,
                                         screen);
    }
}

double
terminal_screen_get_font_scale (TerminalScreen *screen)
{
  g_return_val_if_fail (TERMINAL_IS_SCREEN (screen), 1.0);
  
  return screen->priv->font_scale;
}

static void
terminal_screen_widget_title_changed (GtkWidget      *widget,
                                      TerminalScreen *screen)
{
  terminal_screen_set_dynamic_title (screen,
                                     terminal_widget_get_title (widget));  

  queue_recheck_working_dir (screen);
}

static void
terminal_screen_widget_icon_title_changed (GtkWidget      *widget,
                                           TerminalScreen *screen)
{
  terminal_screen_set_dynamic_icon_title (screen,
                                          terminal_widget_get_icon_title (widget));  

  queue_recheck_working_dir (screen);
}


static void
terminal_screen_widget_child_died (GtkWidget      *term,
                                   TerminalScreen *screen)
{
  TerminalExitAction action;

  screen->priv->child_pid = -1;
  
  action = TERMINAL_EXIT_CLOSE;
  if (screen->priv->profile)
    action = terminal_profile_get_exit_action (screen->priv->profile);
  
  switch (action)
    {
    case TERMINAL_EXIT_CLOSE:
      terminal_screen_close (screen);
      break;
    case TERMINAL_EXIT_RESTART:
      terminal_screen_launch_child (screen);
      break;
    case TERMINAL_EXIT_HOLD:
      break;
    }
}

static void
terminal_screen_widget_selection_changed (GtkWidget      *term,
                                          TerminalScreen *screen)
{
  g_signal_emit (G_OBJECT (screen), signals[SELECTION_CHANGED], 0);
}

static void
terminal_screen_widget_encoding_changed (GtkWidget      *term,
                                         TerminalScreen *screen)
{
  g_signal_emit (G_OBJECT (screen), signals[ENCODING_CHANGED], 0);
}

static void
title_entry_changed (GtkWidget      *entry,
                     TerminalScreen *screen)
{
  char *text;

  text = gtk_editable_get_chars (GTK_EDITABLE (entry), 0, -1);
  
  terminal_screen_set_dynamic_title (screen, text);

  g_free (text);
}

void
terminal_screen_edit_title (TerminalScreen *screen,
                            GtkWindow      *transient_parent)
{
  GtkWindow *old_transient_parent;
  
  if (screen->priv->title_editor == NULL)
    {
      GtkWidget *hbox;
      GtkWidget *entry;
      GtkWidget *label;
      
      old_transient_parent = NULL;      
      
      screen->priv->title_editor =
        gtk_dialog_new_with_buttons (_("Set Title"),
                                     NULL,
                                     GTK_DIALOG_DESTROY_WITH_PARENT,
                                     GTK_STOCK_CLOSE,
                                     GTK_RESPONSE_ACCEPT,
                                     NULL);
      
      g_signal_connect (G_OBJECT (screen->priv->title_editor),
                        "response",
                        G_CALLBACK (gtk_widget_destroy),
                        NULL);

      g_object_add_weak_pointer (G_OBJECT (screen->priv->title_editor),
                                 (void**) &screen->priv->title_editor);

      gtk_window_set_resizable (GTK_WINDOW (screen->priv->title_editor), FALSE);
      
      terminal_util_set_unique_role (GTK_WINDOW (screen->priv->title_editor), "gnome-terminal-change-title");

      gtk_widget_set_name (screen->priv->title_editor, "set-title-dialog");
      gtk_rc_parse_string ("widget \"set-title-dialog\" style \"hig-dialog\"\n");

      gtk_dialog_set_has_separator (GTK_DIALOG (screen->priv->title_editor), FALSE);
      gtk_container_set_border_width (GTK_CONTAINER (screen->priv->title_editor), 12);
      gtk_box_set_spacing (GTK_BOX (GTK_DIALOG (screen->priv->title_editor)->vbox), 12);

      hbox = gtk_hbox_new (FALSE, 12);
      gtk_box_pack_start (GTK_BOX (GTK_DIALOG (screen->priv->title_editor)->vbox), hbox, FALSE, FALSE, 0);      

      label = gtk_label_new_with_mnemonic (_("_Title:"));
      gtk_misc_set_alignment (GTK_MISC (label), 0.0, 0.5);
      gtk_box_pack_start (GTK_BOX (hbox), label, FALSE, FALSE, 0);

      entry = gtk_entry_new ();
      gtk_entry_set_width_chars (GTK_ENTRY (entry), 30);
      gtk_entry_set_activates_default (GTK_ENTRY (entry), TRUE);
      gtk_label_set_mnemonic_widget (GTK_LABEL (label), entry);
      gtk_box_pack_start (GTK_BOX (hbox), entry, TRUE, TRUE, 0);
      
      gtk_widget_grab_focus (entry);
      gtk_dialog_set_default_response (GTK_DIALOG (screen->priv->title_editor), GTK_RESPONSE_ACCEPT);
      
      if (screen->priv->raw_title)
        gtk_entry_set_text (GTK_ENTRY (entry), screen->priv->raw_title);
      
      g_signal_connect (G_OBJECT (entry), "changed",
                        G_CALLBACK (title_entry_changed),
                        screen);

      screen->priv->title_entry = entry;
      g_object_add_weak_pointer (G_OBJECT (screen->priv->title_entry),
                                 (void**) &screen->priv->title_entry);

    }
  else
    {
      old_transient_parent =
        gtk_window_get_transient_for (GTK_WINDOW (screen->priv->title_editor));
    }
    
  if (old_transient_parent != transient_parent)
    {
      gtk_window_set_transient_for (GTK_WINDOW (screen->priv->title_editor),
                                    transient_parent);
      gtk_widget_hide (screen->priv->title_editor); /* re-show the window on its new parent */
    }
  
  gtk_widget_show_all (screen->priv->title_editor);
  gtk_window_present (GTK_WINDOW (screen->priv->title_editor));
}

enum
{
  TARGET_URI_LIST,
  TARGET_UTF8_STRING,
  TARGET_TEXT,
  TARGET_COMPOUND_TEXT,
  TARGET_STRING,
  TARGET_COLOR,
  TARGET_BGIMAGE,
  TARGET_RESET_BG,
  TARGET_TEXT_PLAIN,
  TARGET_MOZ_URL
};

/* Types a dropped address at the shell prompt. A local file is given by its
 * name. The shell sees one word whatever characters the address has.
 */
static void
append_dropped_uri (GString    *command,
                    const char *uri)
{
  char *filename;
  char *quoted;

  filename = g_filename_from_uri (uri, NULL, NULL);
  quoted = g_shell_quote (filename ? filename : uri);

  g_string_append (command, quoted);
  g_string_append_c (command, ' ');

  g_free (quoted);
  g_free (filename);
}

static void  
drag_data_received  (GtkWidget *widget, GdkDragContext *context, 
		     gint x, gint y,
		     GtkSelectionData *selection_data, guint info,
		     guint time,
                     gpointer data)
{
  TerminalScreen *screen;

  screen = TERMINAL_SCREEN (data);
  
  switch (info)
    {
    case TARGET_STRING:
    case TARGET_UTF8_STRING:
    case TARGET_COMPOUND_TEXT:
    case TARGET_TEXT:
      {
        char *str;
        
        str = (char *) gtk_selection_data_get_text (selection_data);

        /*
	 * pass UTF-8 to the terminal widget. The terminal widget
	 * should know which encoding mode it's in and be able
	 * to perform the correct conversion.
         */
        if (str && *str)
	  terminal_widget_write_data_to_child (screen->priv->term,
					       str, strlen (str));
        g_free (str);
      }
      break;

    case TARGET_TEXT_PLAIN:
      {
        if (selection_data->format != 8 ||
            selection_data->length == 0)
          {
            g_printerr (_("text/plain dropped on terminal had wrong format (%d) or length (%d)\n"),
                        selection_data->format,
                        selection_data->length);
            return;
          }
        
        /* FIXME just brazenly ignoring encoding issues... */
        terminal_widget_write_data_to_child (screen->priv->term,
                                             (const char *) selection_data->data,
                                             selection_data->length);
      }
      break;
      
    case TARGET_COLOR:
      {
        guint16 *data = (guint16 *)selection_data->data;
        GdkColor color;
        GdkColor fg;
        TerminalProfile *profile;

        if (selection_data->format != 16 ||
            selection_data->length != 8)
          {
            g_printerr (_("Color dropped on terminal had wrong format (%d) or length (%d)\n"),
                        selection_data->format,
                        selection_data->length);
            return;
          }

        color.red = data[0];
        color.green = data[1];
        color.blue = data[2];

        profile = terminal_screen_get_profile (screen);

        if (profile)
          {
            terminal_profile_set_background_type (profile,
                                                  TERMINAL_BACKGROUND_SOLID);
            terminal_profile_set_use_theme_colors (profile, FALSE);
            
            terminal_profile_get_color_scheme (profile,
                                               &fg, NULL);
            
            terminal_profile_set_color_scheme (profile, &fg, &color);
          }
      }
      break;

    case TARGET_MOZ_URL:
      {
        GString *str;
        GString *command;
        int i;
        const guint16 *char_data;
        int char_len;
        
        /* MOZ_URL is in UCS-2 but in format 8. BROKEN!
         *
         * The data contains the URL, a \n, then the
         * title of the web page.
         */
        if (selection_data->format != 8 ||
            selection_data->length == 0 ||
            (selection_data->length % 2) != 0)
          {
            g_printerr (_("Mozilla url dropped on terminal had wrong format (%d) or length (%d)\n"),
                        selection_data->format,
                        selection_data->length);
            return;
          }

        str = g_string_new (NULL);
        
        char_len = selection_data->length / 2;
        char_data = (const guint16*) selection_data->data;
        i = 0;
        while (i < char_len)
          {
            if (char_data[i] == '\n')
              break;
            
            g_string_append_unichar (str, (gunichar) char_data[i]);
            
            ++i;
          }

        command = g_string_new (NULL);
        append_dropped_uri (command, str->str);

        /* FIXME just brazenly ignoring encoding issues, sending
         * child some UTF-8
         */
        terminal_widget_write_data_to_child (screen->priv->term,
                                             command->str, command->len);

        g_string_free (command, TRUE);
        g_string_free (str, TRUE);
      }
      break;
      
    case TARGET_URI_LIST:
      {
        GString *command;
        char *uri_list;
        char **uris;
        int i;
        
        if (selection_data->format != 8 ||
            selection_data->length == 0)
          {
            g_printerr (_("URI list dropped on terminal had wrong format (%d) or length (%d)\n"),
                        selection_data->format,
                        selection_data->length);
            return;
          }
        
        uri_list = g_strndup ((const char *) selection_data->data,
                              selection_data->length);
        uris = g_uri_list_extract_uris (uri_list);
        g_free (uri_list);

        command = g_string_new (NULL);
        for (i = 0; uris[i] != NULL; i++)
          append_dropped_uri (command, uris[i]);

        terminal_widget_write_data_to_child (screen->priv->term,
                                             command->str, command->len);

        g_string_free (command, TRUE);
        g_strfreev (uris);
      }
      break;
      
    case TARGET_BGIMAGE:
      {
        char *uri_list;
        char **uris;
        gboolean exactly_one;
        
        if (selection_data->format != 8 ||
            selection_data->length == 0)
          {
            g_printerr (_("Image filename dropped on terminal had wrong format (%d) or length (%d)\n"),
                        selection_data->format,
                        selection_data->length);
            return;
          }
        
        uri_list = g_strndup ((const char *) selection_data->data,
                              selection_data->length);

	uris = g_strsplit (uri_list, "\r\n", 0);

	exactly_one = uris[0] != NULL && (uris[1] == NULL || uris[1][0] == '\0');

        if (exactly_one)
          {
            TerminalProfile *profile;
            char *filename;
            GError *err;

            err = NULL;
            filename = g_filename_from_uri (uris[0],
                                            NULL,
                                            &err);

            if (err)
              {
                g_printerr (_("Error converting URI \"%s\" into filename: %s\n"),
                            uris[0], err->message);

                g_error_free (err);
              }

            profile = terminal_screen_get_profile (screen);
            
            if (filename && profile)
              {
                terminal_profile_set_background_type (profile,
                                                      TERMINAL_BACKGROUND_IMAGE);
                
                terminal_profile_set_background_image_file (profile,
                                                            filename);
              }

            g_free (filename);
          }

        g_strfreev (uris);
        g_free (uri_list);
      }
      break;
    case TARGET_RESET_BG:
      {
        TerminalProfile *profile;

        profile = terminal_screen_get_profile (screen);
        
        if (profile)
          {
            terminal_profile_set_background_type (profile,
                                                  TERMINAL_BACKGROUND_SOLID);
          }
      }
      break;
    }
}

static void
terminal_screen_setup_dnd (TerminalScreen *screen)
{
  static GtkTargetEntry target_table[] = {
    { "application/x-color", 0, TARGET_COLOR },
    { "property/bgimage",    0, TARGET_BGIMAGE },
    { "x-special/gnome-reset-background", 0, TARGET_RESET_BG },
    { "text/uri-list",  0, TARGET_URI_LIST },
    { "text/x-moz-url",  0, TARGET_MOZ_URL },
    { "UTF8_STRING", 0, TARGET_UTF8_STRING },
    { "COMPOUND_TEXT", 0, TARGET_COMPOUND_TEXT },
    { "TEXT", 0, TARGET_TEXT },
    { "STRING",     0, TARGET_STRING },
    /* text/plain problematic, we don't know its encoding */
    { "text/plain", 0, TARGET_TEXT_PLAIN }
    /* add when gtk supports it perhaps */
    /* { "text/unicode", 0, TARGET_TEXT_UNICODE } */
  };
  
  g_signal_connect (G_OBJECT (screen->priv->term), "drag_data_received",
                    G_CALLBACK (drag_data_received), screen);
  
  gtk_drag_dest_set (GTK_WIDGET (screen->priv->term),
                     GTK_DEST_DEFAULT_MOTION |
                     GTK_DEST_DEFAULT_HIGHLIGHT |
                     GTK_DEST_DEFAULT_DROP,
                     target_table, G_N_ELEMENTS (target_table),
                     GDK_ACTION_COPY);
}
