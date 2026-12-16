/* GLIB - Library of useful routines for C programming
 * Copyright (C) 2002  Soeren Sandmann (sandmann@daimi.au.dk)
 *
 * arch-tag: Definitions for RBSequence - a fast ordered-sequence
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.	 See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, write to the
 * Free Software Foundation, Inc., 59 Temple Place - Suite 330,
 * Boston, MA 02111-1307, USA.
 */

#include <glib.h>

#ifndef __GSEQUENCE_H__
#define __GSEQUENCE_H__

typedef struct _RBSequence      RBSequence;
typedef struct _RBSequenceNode *RBSequencePtr;

/* RBSequence */
RBSequence *  rb_sequence_new                (GDestroyNotify           data_destroy);
void         rb_sequence_free               (RBSequence               *seq);
void         rb_sequence_sort               (RBSequence               *seq,
					    GCompareDataFunc         cmp_func,
					    gpointer                 cmp_data);
void         rb_sequence_append             (RBSequence               *seq,
					    gpointer                 data);
void         rb_sequence_prepend            (RBSequence               *seq,
					    gpointer                 data);
void         rb_sequence_insert             (RBSequencePtr             ptr,
					    gpointer                 data);
void         rb_sequence_remove             (RBSequencePtr             ptr);
RBSequencePtr rb_sequence_insert_sorted      (RBSequence               *seq,
					    gpointer                 data,
					    GCompareDataFunc         cmp_func,
					    gpointer                 cmp_data);
void         rb_sequence_insert_sequence    (RBSequencePtr             ptr,
					    RBSequence               *other_seq);
void         rb_sequence_concatenate        (RBSequence               *seq1,
					    RBSequence               *seq);
void         rb_sequence_remove_range       (RBSequencePtr             begin,
					    RBSequencePtr             end,
					    RBSequence              **removed);
gint	     rb_sequence_get_length         (RBSequence               *seq);
RBSequencePtr rb_sequence_get_end_ptr        (RBSequence               *seq);
RBSequencePtr rb_sequence_get_begin_ptr      (RBSequence               *seq);
RBSequencePtr rb_sequence_get_ptr_at_pos     (RBSequence               *seq,
					    gint                     pos);

/* RBSequencePtr */
gboolean     rb_sequence_ptr_is_end         (RBSequencePtr             ptr);
gboolean     rb_sequence_ptr_is_begin       (RBSequencePtr             ptr);
gint         rb_sequence_ptr_get_position   (RBSequencePtr             ptr);
RBSequencePtr rb_sequence_ptr_next           (RBSequencePtr             ptr);
RBSequencePtr rb_sequence_ptr_prev           (RBSequencePtr             ptr);
RBSequencePtr rb_sequence_ptr_move           (RBSequencePtr             ptr,
					    guint                    leap);
void         rb_sequence_ptr_sort_changed   (RBSequencePtr	     ptr,
					    GCompareDataFunc	     cmp_func,
					    gpointer		     cmp_data);
gpointer     rb_sequence_ptr_get_data       (RBSequencePtr             ptr);

/* search */

/* return TRUE if you want to be called again with two
 * smaller segments
 */
typedef gboolean (* RBSequenceSearchFunc) (RBSequencePtr begin,
					  RBSequencePtr end,
					  gpointer     data);

void         rb_sequence_search             (RBSequence               *seq,
					    RBSequenceSearchFunc      f,
					    gpointer                 data);

/* debug */
gint         rb_sequence_calc_tree_height   (RBSequence               *seq);

#endif /* __GSEQUENCE_H__ */
