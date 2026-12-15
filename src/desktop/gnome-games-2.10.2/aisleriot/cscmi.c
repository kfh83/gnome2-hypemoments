/* AisleRiot - cscmi.h
 * Copyright (C) 1998, 2003 Jonathan Blandford <jrb@mit.edu>
 *
 * This game is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2, or (at your option)
 * any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307
 * USA
 */

#ifdef HAVE_CONFIG_H
#include <config.h>
#endif

#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "cscmi.h"
#include "sol.h"
#include "slot.h"
#include "menu.h"
#include "draw.h"

/* Generic game data */
typedef struct {
  SCM start_game_lambda;
  SCM button_pressed_lambda;
  SCM button_released_lambda;
  SCM button_clicked_lambda;
  SCM button_double_clicked_lambda;
  SCM game_over_lambda;
  SCM winning_game_lambda;
  SCM hint_lambda;
  SCM get_options_lambda;
  SCM apply_options_lambda;
  SCM timeout_lambda;
} lambda_data;

lambda_data* game_data = NULL;

/* Scheme to C functions... */

void add_slot(SCM slot_data) 
{
  hslot_type hslot = malloc(sizeof(slot_type));
  SCM slot_placement = scm_caddr (slot_data);
  SCM slot_type = scm_car (slot_placement);
  SCM slot_pos = scm_cadr (slot_placement);

  hslot->id = scm_to_int (scm_car (slot_data));
  hslot->cards = new_deck (scm_cadr (slot_data));
  hslot->x = scm_to_double (scm_car (slot_pos));
  hslot->y = scm_to_double (scm_cadr (slot_pos));
  
  hslot->dx = hslot->dy = 0;
  hslot->expansion_depth = 0;

  if (scm_is_eq (slot_type, scm_from_utf8_symbol ("expanded"))) {
    hslot->dy = y_expanded_offset;
  }
  else if (scm_is_eq (slot_type, scm_from_utf8_symbol ("expanded-right"))) {
    hslot->dx = x_expanded_offset;
  }
  else if (scm_is_eq (slot_type, scm_from_utf8_symbol ("partially-expanded"))) {
    hslot->dy = y_expanded_offset;
    hslot->expansion_depth = scm_to_int (scm_caddr (slot_placement));
  }
  else if (scm_is_eq (slot_type, scm_from_utf8_symbol ("partially-expanded-right"))) {
    hslot->dx = x_expanded_offset;
    hslot->expansion_depth = scm_to_int (scm_caddr (slot_placement));
  }

  hslot->length = hslot->exposed = 0;
  update_slot_length(hslot);

  slot_list = g_list_append (slot_list, hslot);
}

hcard_type new_card(SCM card_data) 
{
  hcard_type temp_card = malloc(sizeof(card_type));

  temp_card->value = scm_to_int (scm_car (card_data));
  temp_card->suit = scm_to_int (scm_cadr (card_data));
  temp_card->direction = !(scm_is_true (scm_caddr (card_data)));

  return temp_card;
}

GList* new_deck(SCM deck_data) 
{
  SCM list_el;
  GList* temp_deck = NULL;

  if (scm_is_true (deck_data)) {
    for (list_el = deck_data; !scm_is_null (list_el); list_el = scm_cdr (list_el))
      add_card(&temp_deck, new_card(scm_car(list_el)));
  }
  
  return g_list_reverse(temp_deck);
}

/* C to Scheme functions... */
SCM make_card(hcard_type card) 
{
  return scm_cons(scm_from_long(card->value),
		 scm_cons(scm_from_long(card->suit),
			  scm_cons(scm_from_bool(!card->direction), SCM_EOL)));
}

/* Scheme functions */
static SCM scm_gettext(SCM message)
{
  char *input;
  const char *output;
  SCM retval;

  input = scm_to_locale_string (message);
  output = _(input);
  retval = scm_from_locale_string (output);
  free (input);

  return retval;
}

static SCM scm_undo_set_sensitive (SCM in_state)
{
  gboolean state;

  state = scm_is_true (in_state) ? TRUE : FALSE;
  undo_set_sensitive (state);

  return SCM_EOL;
}

static SCM scm_redo_set_sensitive (SCM in_state)
{
  gboolean state;

  state = scm_is_true (in_state) ? TRUE : FALSE;
  redo_set_sensitive (state);

  return SCM_EOL;
}

static SCM scm_set_statusbar_message(SCM message)
{
  char *str = scm_to_locale_string (message);

  gnome_appbar_clear_stack (GNOME_APPBAR (GNOME_APP (app)->statusbar));
  gnome_appbar_push (GNOME_APPBAR(GNOME_APP (app)->statusbar), _(str));
  free (str);
  return SCM_EOL;
}

static SCM scm_set_surface_layout(SCM surface) 
{
  if (!scm_is_null (surface)) {
    SCM list_el;
  
    delete_surface();

    for (list_el = surface; !scm_is_null (list_el); list_el = scm_cdr (list_el))
      add_slot(scm_car(list_el));
  }
  return SCM_EOL;
}


static SCM scm_reset_surface(void) 
{
  delete_surface();
  return SCM_EOL;
}

static SCM gg_scm_add_slot(SCM slot) 
{
  add_slot(slot);
  return SCM_EOL;
}

static SCM scm_set_slot_y_expansion(SCM scm_slot_id, SCM new_exp_val)
{
  hslot_type slot = get_slot(scm_to_int(scm_slot_id));
  slot->dy = scm_to_double (new_exp_val);
  return SCM_EOL;
}

static SCM scm_set_slot_x_expansion(SCM scm_slot_id, SCM new_exp_val)
{
  hslot_type slot = get_slot(scm_to_int(scm_slot_id));
  slot->dx = scm_to_double (new_exp_val);
  return SCM_EOL;
}

static SCM scm_get_slot(SCM scm_slot_id) 
{
  SCM cards = SCM_EOL;
  hslot_type slot = get_slot(scm_to_int(scm_slot_id));
  GList* tempcard;
  if (slot) {
    for (tempcard = slot->cards; tempcard; tempcard = tempcard->next)
      cards = scm_cons(make_card(tempcard->data), cards);

    cards = scm_cons(scm_slot_id, scm_cons(cards, SCM_EOL));
  }
  return cards; 
}

static SCM scm_set_cards(SCM scm_slot_id, SCM new_cards) 
{
  hslot_type hslot = get_slot(scm_to_int(scm_slot_id));
  GList* tempptr;
  
  for (tempptr = hslot->cards; tempptr; tempptr = tempptr->next)
    free(tempptr->data);
  g_list_free(hslot->cards);

  hslot->cards = new_deck(new_cards);
  update_slot_length(hslot);

  return SCM_BOOL_T;
}

static void unprotect_game_data(lambda_data *gd)
{
  scm_gc_unprotect_object(gd->start_game_lambda);
  scm_gc_unprotect_object(gd->button_pressed_lambda);
  scm_gc_unprotect_object(gd->button_released_lambda);
  scm_gc_unprotect_object(gd->button_clicked_lambda);
  scm_gc_unprotect_object(gd->button_double_clicked_lambda);
  scm_gc_unprotect_object(gd->game_over_lambda);
  scm_gc_unprotect_object(gd->winning_game_lambda);
  scm_gc_unprotect_object(gd->hint_lambda);
  scm_gc_unprotect_object(gd->get_options_lambda);
  scm_gc_unprotect_object(gd->apply_options_lambda);
  scm_gc_unprotect_object(gd->timeout_lambda);
}

static SCM scm_set_lambda(SCM start_game_lambda, 
                          SCM pressed_lambda, 
                          SCM released_lambda, 
                          SCM clicked_lambda, 
                          SCM dbl_clicked_lambda,
                          SCM game_over_lambda,
                          SCM winning_game_lambda,
                          SCM hint_lambda,
                          SCM rest) 
{
  if (game_data)
    unprotect_game_data(game_data);
  else
    game_data = malloc(sizeof(lambda_data));
  game_data->start_game_lambda = scm_gc_protect_object(start_game_lambda);
  game_data->button_pressed_lambda = scm_gc_protect_object(pressed_lambda);
  game_data->button_released_lambda = scm_gc_protect_object(released_lambda);
  game_data->button_clicked_lambda = scm_gc_protect_object(clicked_lambda);
  game_data->button_double_clicked_lambda = scm_gc_protect_object(dbl_clicked_lambda);
  game_data->game_over_lambda = scm_gc_protect_object(game_over_lambda);
  game_data->winning_game_lambda = scm_gc_protect_object(winning_game_lambda);
  game_data->hint_lambda = scm_gc_protect_object(hint_lambda);
  game_data->get_options_lambda = scm_gc_protect_object(scm_car(rest));
  game_data->apply_options_lambda = scm_gc_protect_object(scm_cadr(rest));
  game_data->timeout_lambda = scm_gc_protect_object(scm_caddr(rest));

  return SCM_EOL;
}

static SCM scm_myrandom(SCM range) 
{
  return scm_from_long(g_random_int_range(0, scm_to_int(range)));
}

static SCM scm_get_score(void) 
{
  return scm_from_long(score);
}

static SCM scm_set_score(SCM new) 
{
  score = scm_to_int(new);
  set_score();
  return scm_from_long(score);
}

static SCM scm_add_to_score(SCM new) 
{
  score += scm_to_int(new);
  set_score();
  return scm_from_long(score);
}

static SCM scm_set_timeout (SCM new) 
{
  timeout = scm_to_int(new);
  return new;
}

static SCM scm_get_timeout (void) 
{
  return scm_from_long(timeout);
}

void cscm_init () 
{
  scm_c_define_gsubr("set-statusbar-message", 1, 0, 0, scm_set_statusbar_message);
  scm_c_define_gsubr("set-surface-layout", 1, 0, 0, scm_set_surface_layout);
  scm_c_define_gsubr("reset-surface", 0, 0, 0, scm_reset_surface);
  scm_c_define_gsubr("add-slot", 1, 0, 0, gg_scm_add_slot);
  scm_c_define_gsubr("get-slot", 1, 0, 0, scm_get_slot);  
  scm_c_define_gsubr("set-cards-c!", 2, 0, 0, scm_set_cards);
  scm_c_define_gsubr("set-slot-y-expansion!", 2, 0, 0, scm_set_slot_y_expansion);
  scm_c_define_gsubr("set-slot-x-expansion!", 2, 0, 0, scm_set_slot_x_expansion);
  scm_c_define_gsubr("set-lambda", 8, 0, 1, scm_set_lambda);
  scm_c_define_gsubr("random", 1, 0, 0, scm_myrandom);
  scm_c_define_gsubr("get-score", 0, 0, 0, scm_get_score);  
  scm_c_define_gsubr("set-score!", 1, 0, 0, scm_set_score);
  scm_c_define_gsubr("get-timeout", 0, 0, 0, scm_get_timeout);  
  scm_c_define_gsubr("set-timeout!", 1, 0, 0, scm_set_timeout);
  scm_c_define_gsubr("add-to-score!", 1, 0, 0, scm_add_to_score);
  scm_c_define_gsubr("_", 1, 0, 0, scm_gettext);
  scm_c_define_gsubr("undo-set-sensitive", 1, 0, 0, scm_undo_set_sensitive);
  scm_c_define_gsubr("redo-set-sensitive", 1, 0, 0, scm_redo_set_sensitive);
  eval_installed_file ("sol.scm");
}

typedef struct
{
  SCM lambda;
  int n_args;
  SCM arg1;
  SCM arg2;
  SCM arg3;
  SCM retval;
} CallData;


static SCM
cscmi_call_lambda (void *user_data)
{
  CallData *call_data = user_data;
  switch (call_data->n_args)
    {
    case 0:
      call_data->retval = scm_call_0 (call_data->lambda);
      break;
    case 1:
      call_data->retval = scm_call_1 (call_data->lambda, call_data->arg1);
      break;
    case 2:
      call_data->retval = scm_call_2 (call_data->lambda, call_data->arg1, call_data->arg2);
      break;
    case 3:
      call_data->retval = scm_call_3 (call_data->lambda, call_data->arg1, call_data->arg2, call_data->arg3);
      break;
    default:
      g_assert_not_reached ();
    }

  return SCM_EOL;
}

extern guint32 seed;
extern gchar *filename;

static void
write_str (int fd, const char *str)
{
  size_t len = strlen (str);
  while (len > 0) {
    ssize_t n = write (fd, str, len);
    if (n <= 0)
      break;
    str += n;
    len -= (size_t) n;
  }
}

static void
cscmi_write_exception_details (int error_fd,
			       SCM tag,
			       SCM throw_args)
{
  char *message;
  SCM port;
  GList *slots;
  GList *slot_list;

  message = g_strdup_printf ("Variation: %s\n", filename ? filename : game_file);
  write_str (error_fd, message);
  g_free (message);

  message = g_strdup_printf ("Seed: %u\n", seed);
  write_str (error_fd, message);
  g_free (message);
  
  write_str (error_fd, "Scheme error:\n\t");

  port = scm_fdopen (scm_from_int (error_fd),
		     scm_from_locale_string ("w"));
  scm_display (throw_args, port);
  scm_force_output (port);

  write_str (error_fd, "\nScheme tag:\n\t");
  scm_display (tag, port);
  scm_force_output (port);

  write_str (error_fd, "\n\nDeck State:\n");
  slots = get_slot_list ();
  if (slots)
    {
      for (slot_list = slots; slot_list; slot_list = slot_list->next)
	{
	  hslot_type slot;
	  GList *card_list;

	  slot = slot_list->data;
	  message = g_strdup_printf ("\tSlot %d\n", slot->id);
	  write_str (error_fd, message);
	  g_free (message);
	  if (slot->cards)
	    {
	      int count = 0;
	      for (card_list = slot->cards; card_list; card_list = card_list->next)
		{
		  hcard_type card = card_list->data;

		  if (count == 0)
		    write_str (error_fd, "\t\t");
		  else
		    write_str (error_fd, ", ");

		  message = g_strdup_printf ("(%d %d %s)",
					     card->suit,
					     card->value,
					     card->direction ? "#t" : "#f");
		  write_str (error_fd, message);
		  g_free (message);
		  count ++;
		  if (count == 5)
		    {
		      write_str (error_fd, "\n");
		      count = 0;
		    }
		}
	      if (count != 0)
		{
		  write_str (error_fd, "\n");
		}
	    }
	  else
	    {
	      write_str (error_fd, "\t\t(Empty)\n");
	    }
	}
    }
  else
    {
      write_str (error_fd, "\tNo cards in deck\n");
    }
}

/* Called when we get an exception from guile.  We launch bug-buddy with the
 * exception information:
 */
static SCM
cscmi_catch_handler (gpointer data,
		     SCM      tag,
		     SCM      throw_args)
{
  int error_fd;
  gchar *error_file;
  GError *error = NULL;
  gchar *exec_str;

  error_fd = g_file_open_tmp ("arcrashXXXXXX",
			      &error_file,
			      &error);
  if (error)
    {
      GtkWidget *message_dialog;

      message_dialog = gtk_message_dialog_new (NULL,
					       GTK_DIALOG_DESTROY_WITH_PARENT,
					       GTK_MESSAGE_ERROR,
					       GTK_BUTTONS_OK,
					       _("A scheme exception occured and we were unable to create a temporary file to report it:\n\n%s"),
					       error->message);
      gtk_dialog_run (GTK_DIALOG (message_dialog));
      exit (1);
    }
  cscmi_write_exception_details (error_fd, tag, throw_args);
  close (error_fd);

  exec_str = g_strdup_printf ("bug-buddy --package=gnome-games --package-version=%s --appname=aisleriot --kill=%d --include=%s",
			      VERSION,
			      getpid (),
			      error_file);
  if (system (exec_str) != 0) {
    /* ignore */
  }
  g_free (exec_str);
  unlink (error_file);
  g_free (error_file);
  exit (1);
}

static SCM
cscmi_invoke (CallData *call_data)
{
  scm_internal_catch (SCM_BOOL_T,
		      cscmi_call_lambda,
		      call_data,
		      cscmi_catch_handler,
		      NULL);
  return call_data->retval;
}

SCM
cscmi_start_game_lambda (void)
{
  CallData call_data = { 0 };

  call_data.lambda = game_data->start_game_lambda;
  call_data.n_args = 0;
  return cscmi_invoke (&call_data);
}

SCM
cscmi_button_pressed_lambda (SCM slot_id,
			     SCM cards)
{
  CallData call_data = { 0 };

  call_data.lambda = game_data->button_pressed_lambda;
  call_data.n_args = 2;
  call_data.arg1 = slot_id;
  call_data.arg2 = cards;
  return cscmi_invoke (&call_data);
}

SCM
cscmi_button_released_lambda (SCM start_slot,
			      SCM cards,
			      SCM end_slot)
{
  CallData call_data = { 0 };

  call_data.lambda = game_data->button_released_lambda;
  call_data.n_args = 3;
  call_data.arg1 = start_slot;
  call_data.arg2 = cards;
  call_data.arg3 = end_slot;
  return cscmi_invoke (&call_data);
}

SCM
cscmi_button_clicked_lambda (SCM slot_id)
{
  CallData call_data = { 0 };

  call_data.lambda = game_data->button_clicked_lambda;
  call_data.n_args = 1;
  call_data.arg1 = slot_id;
  return cscmi_invoke (&call_data);
}

SCM
cscmi_button_double_clicked_lambda (SCM slot_id)
{
  CallData call_data = { 0 };

  call_data.lambda = game_data->button_double_clicked_lambda;
  call_data.n_args = 1;
  call_data.arg1 = slot_id;
  return cscmi_invoke (&call_data);
}

SCM
cscmi_game_over_lambda (void)
{
  CallData call_data = { 0 };

  call_data.lambda = game_data->game_over_lambda;
  call_data.n_args = 0;
  return cscmi_invoke (&call_data);
}

SCM
cscmi_winning_game_lambda (void)
{
  CallData call_data = { 0 };

  call_data.lambda = game_data->winning_game_lambda;
  call_data.n_args = 0;
  return cscmi_invoke (&call_data);
}

SCM
cscmi_hint_lambda (void)
{
  CallData call_data = { 0 };

  call_data.lambda = game_data->hint_lambda;
  call_data.n_args = 0;
  return cscmi_invoke (&call_data);
}

SCM
cscmi_get_options_lambda (void)
{
  CallData call_data = { 0 };

  call_data.lambda = game_data->get_options_lambda;
  call_data.n_args = 0;
  return cscmi_invoke (&call_data);
}

SCM
cscmi_apply_options_lambda (SCM options)
{
  CallData call_data = { 0 };

  call_data.lambda = game_data->apply_options_lambda;
  call_data.n_args = 1;
  call_data.arg1 = options;
  return cscmi_invoke (&call_data);
}

SCM
cscmi_timeout_lambda (void)
{
  CallData call_data = { 0 };

  call_data.lambda = game_data->timeout_lambda;
  call_data.n_args = 0;
  return cscmi_invoke (&call_data);
}
