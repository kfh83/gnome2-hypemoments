/* GLIB - Library of useful routines for C programming
 * Copyright (C) 2002  Soeren Sandmann (sandmann@daimi.au.dk)
 *
 * arch-tag: Implementation of RBSequence - a fast ordered-sequence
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

#include "gsequence.h"

typedef struct _RBSequenceNode RBSequenceNode;

struct _RBSequence {
    RBSequenceNode *node;	/* does not necessarily point to the root.
				 * You can splay it if you want it to
				 */
    GDestroyNotify data_destroy_notify;
};

struct _RBSequenceNode {
    guint is_end  : 1;
    gint  n_nodes : 31;		/* number of nodes below this node,
				 * including this node
				 */
    RBSequenceNode *parent;
    RBSequenceNode *left;
    RBSequenceNode *right;

    RBSequence *sequence;
    
    gpointer data;
};

static RBSequenceNode *rb_sequence_node_new          (gpointer          data);
static RBSequenceNode *rb_sequence_node_find_first   (RBSequenceNode    *node);
static RBSequenceNode *rb_sequence_node_find_last    (RBSequenceNode    *node);
static RBSequenceNode *rb_sequence_node_find_by_pos  (RBSequenceNode    *node,
						    gint pos);
static RBSequenceNode *rb_sequence_node_prev         (RBSequenceNode    *node);
static RBSequenceNode *rb_sequence_node_next         (RBSequenceNode    *node);
static gint           rb_sequence_node_get_pos (RBSequenceNode    *node);
static RBSequence     *rb_sequence_node_get_sequence (RBSequenceNode    *node);
static RBSequenceNode *rb_sequence_node_find_closest (RBSequenceNode    *node,
						    RBSequenceNode    *other,
						    GCompareDataFunc  cmp,
						    gpointer          data);
static gint           rb_sequence_node_get_length   (RBSequenceNode    *node);
static void           rb_sequence_node_free         (RBSequenceNode    *node,
						    GDestroyNotify    destroy);
#if 0
static gboolean       rb_sequence_node_is_singleton (RBSequenceNode    *node);
#endif
static void           rb_sequence_node_split        (RBSequenceNode    *node,
						    RBSequenceNode   **left,
						    RBSequenceNode   **right);
static void           rb_sequence_node_insert_before (RBSequenceNode *node,
						     RBSequenceNode *new);
static void           rb_sequence_node_remove        (RBSequenceNode *node);
static void           rb_sequence_node_insert_sorted (RBSequenceNode *node,
						     RBSequenceNode *new,
						     GCompareDataFunc cmp_func,
						     gpointer cmp_data);


/* RBSequence */
RBSequence *
rb_sequence_new                (GDestroyNotify           data_destroy)
{
    RBSequence *seq = g_new (RBSequence, 1);
    seq->data_destroy_notify = data_destroy;

    seq->node = rb_sequence_node_new (NULL);
    seq->node->is_end = TRUE;
    seq->node->sequence = seq;
    
    return seq;
}

void
rb_sequence_free               (RBSequence               *seq)
{
    g_return_if_fail (seq != NULL);

    rb_sequence_node_free (seq->node, seq->data_destroy_notify);

    g_free (seq);
}

#if 0
static void
flatten_nodes (RBSequenceNode *node, GList **list)
{
    g_print ("flatten %p\n", node);
    if (!node)
	return;
    else if (rb_sequence_node_is_singleton (node))
	*list = g_list_prepend (*list, node);
    else
    {
	RBSequenceNode *left;
	RBSequenceNode *right;

	rb_sequence_node_split (node, &left, &right);

	flatten_nodes (left, list);
	flatten_nodes (right, list);
    }
}
#endif

typedef struct SortInfo SortInfo;
struct SortInfo {
    GCompareDataFunc cmp;
    gpointer data;
};

static gint
node_compare (gconstpointer n1, gconstpointer n2, gpointer data)
{
    SortInfo *info = data;
    const RBSequenceNode *node1 = n1;
    const RBSequenceNode *node2 = n2;

    if (node1->is_end)
	return 1;
    else if (node2->is_end)
	return -1;
    else
	return (* info->cmp) (node1->data, node2->data, info->data);
}

void
rb_sequence_append             (RBSequence               *seq,
			       gpointer                 data)
{
    RBSequenceNode *node, *last;

    g_return_if_fail (seq != NULL);

    node = rb_sequence_node_new (data);
    node->sequence = seq;
    last = rb_sequence_node_find_last (seq->node);
    rb_sequence_node_insert_before (last, node);
}

void
rb_sequence_prepend            (RBSequence               *seq,
			       gpointer                 data)
{
    RBSequenceNode *node, *second;

    g_return_if_fail (seq != NULL);
    
    node = rb_sequence_node_new (data);
    node->sequence = seq;
    second = rb_sequence_node_next (rb_sequence_node_find_first (seq->node));
    
    rb_sequence_node_insert_before (second, node);
}

void
rb_sequence_insert             (RBSequencePtr             ptr,
			       gpointer                 data)
{
    RBSequenceNode *node;
    
    g_return_if_fail (ptr != NULL);

    node = rb_sequence_node_new (data);
    node->sequence = ptr->sequence;

    rb_sequence_node_insert_before (ptr, node);
}

static void
rb_sequence_unlink (RBSequence *seq,
		   RBSequenceNode *node)
{
    g_assert (!node->is_end);

    seq->node = rb_sequence_node_next (node);

    g_assert (seq->node);
    g_assert (seq->node != node);

    rb_sequence_node_remove (node);
}

void
rb_sequence_remove             (RBSequencePtr             ptr)
{
    RBSequence *seq;
    
    g_return_if_fail (ptr != NULL);
    g_return_if_fail (!ptr->is_end);

    seq = rb_sequence_node_get_sequence (ptr); 
    rb_sequence_unlink (seq, ptr);
    rb_sequence_node_free (ptr, seq->data_destroy_notify);
}

void
rb_sequence_sort               (RBSequence               *seq,
			       GCompareDataFunc         cmp_func,
			       gpointer                 cmp_data)
{
    RBSequence *tmp;
    RBSequenceNode *begin, *end;

    g_return_if_fail (seq != NULL);
    g_return_if_fail (cmp_func != NULL);

    begin = rb_sequence_get_begin_ptr (seq);
    end   = rb_sequence_get_end_ptr (seq);

    rb_sequence_remove_range (begin, end, &tmp);

    while (rb_sequence_get_length (tmp) > 0)
    {
	RBSequenceNode *node = rb_sequence_get_begin_ptr (tmp);
	rb_sequence_unlink (tmp, node);

	rb_sequence_node_insert_sorted (seq->node, node, cmp_func, cmp_data);
    }

    rb_sequence_free (tmp);
}

gpointer
rb_sequence_ptr_get_data           (RBSequencePtr             ptr)
{
    g_return_val_if_fail (ptr != NULL, NULL);
    g_return_val_if_fail (!ptr->is_end, NULL);

    return ptr->data;
}

RBSequencePtr
rb_sequence_insert_sorted      (RBSequence               *seq,
			       gpointer                 data,
			       GCompareDataFunc         cmp_func,
			       gpointer                 cmp_data)
{
    RBSequenceNode *new_node = rb_sequence_node_new (data);
    new_node->sequence = seq;
    rb_sequence_node_insert_sorted (seq->node, new_node, cmp_func, cmp_data);
    return new_node;
}

void
rb_sequence_insert_sequence    (RBSequencePtr             ptr,
			       RBSequence               *other_seq)
{
    RBSequenceNode *last;

    g_return_if_fail (other_seq != NULL);
    g_return_if_fail (ptr != NULL);

    last = rb_sequence_node_find_last (other_seq->node);
    rb_sequence_node_insert_before (ptr, last);
    rb_sequence_node_remove (last);
    rb_sequence_node_free (last, NULL);
    other_seq->node = NULL;
    rb_sequence_free (other_seq);
}

void
rb_sequence_concatenate        (RBSequence               *seq1,
			       RBSequence               *seq2)
{
    RBSequenceNode *last;

    g_return_if_fail (seq1 != NULL);
    g_return_if_fail (seq2 != NULL);
    
    last = rb_sequence_node_find_last (seq1->node);
    rb_sequence_insert_sequence (last, seq2);
}

/*
 * The new sequence inherits the destroy notify from the sequence that
 * beign and end comes from
 */
void
rb_sequence_remove_range       (RBSequencePtr             begin,
			       RBSequencePtr             end,
			       RBSequence              **removed)
{
    RBSequence *seq;
    RBSequenceNode *s1, *s2, *s3;

    seq = rb_sequence_node_get_sequence (begin);

    g_assert (end != NULL);
    
    g_return_if_fail (seq == rb_sequence_node_get_sequence (end));

    rb_sequence_node_split (begin, &s1, &s2);
    rb_sequence_node_split (end, NULL, &s3);

    if (s1)
	rb_sequence_node_insert_before (s3, s1);

    seq->node = s3;

    if (removed)
    {
	*removed = rb_sequence_new (seq->data_destroy_notify);
	rb_sequence_node_insert_before ((*removed)->node, s2);
    }
    else
    {
	rb_sequence_node_free (s2, seq->data_destroy_notify);
    }
}

gint
rb_sequence_get_length         (RBSequence               *seq)
{
    return rb_sequence_node_get_length (seq->node) - 1;
}

RBSequencePtr
rb_sequence_get_end_ptr        (RBSequence               *seq)
{
    g_return_val_if_fail (seq != NULL, NULL);
    return rb_sequence_node_find_last (seq->node);
}

RBSequencePtr
rb_sequence_get_begin_ptr      (RBSequence               *seq)
{
    g_return_val_if_fail (seq != NULL, NULL);
    return rb_sequence_node_find_first (seq->node);
}

/*
 * if pos > number of items or -1, will return end pointer
 */
RBSequencePtr
rb_sequence_get_ptr_at_pos     (RBSequence               *seq,
			       gint                     pos)
{
    gint len;
    
    g_return_val_if_fail (seq != NULL, NULL);

    len = rb_sequence_get_length (seq);

    if (pos > len || pos == -1)
	pos = len;

    return rb_sequence_node_find_by_pos (seq->node, pos);
}


/* RBSequencePtr */
gboolean
rb_sequence_ptr_is_end         (RBSequencePtr             ptr)
{
    g_return_val_if_fail (ptr != NULL, FALSE);
    return ptr->is_end;
}

gboolean
rb_sequence_ptr_is_begin       (RBSequencePtr             ptr)
{
    return (rb_sequence_node_prev (ptr) == ptr);
}

gint
rb_sequence_ptr_get_position   (RBSequencePtr             ptr)
{
    g_return_val_if_fail (ptr != NULL, -1);

    return rb_sequence_node_get_pos (ptr);
}

RBSequencePtr
rb_sequence_ptr_next           (RBSequencePtr             ptr)
{
    g_return_val_if_fail (ptr != NULL, NULL);

    return rb_sequence_node_next (ptr);
}

RBSequencePtr
rb_sequence_ptr_prev           (RBSequencePtr             ptr)
{
    g_return_val_if_fail (ptr != NULL, NULL);

    return rb_sequence_node_prev (ptr);
}

RBSequencePtr
rb_sequence_ptr_move           (RBSequencePtr             ptr,
			       guint                    delta)
{
    gint new_pos;
    
    g_return_val_if_fail (ptr != NULL, NULL);

    new_pos = rb_sequence_node_get_pos (ptr) + delta;
    
    return rb_sequence_node_find_by_pos (ptr, new_pos);
}

void
rb_sequence_ptr_sort_changed  (RBSequencePtr	     ptr,
			      GCompareDataFunc	     cmp_func,
			      gpointer		     cmp_data)
{
    RBSequence *seq;
    
    g_return_if_fail (!ptr->is_end);
    
    seq = rb_sequence_node_get_sequence (ptr); 
    rb_sequence_unlink (seq, ptr);
    rb_sequence_node_insert_sorted (seq->node, ptr, cmp_func, cmp_data);
}

/* search
 *
 * The only restriction on the search function is that it
 * must not delete any nodes. It is permitted to insert new nodes,
 * but the caller should "know what he is doing"
 */
void
rb_sequence_search             (RBSequence               *seq,
			       RBSequenceSearchFunc      f,
			       gpointer                 data)
{
    GQueue *intervals = g_queue_new ();

    g_queue_push_tail (intervals, rb_sequence_node_find_first (seq->node));
    g_queue_push_tail (intervals, rb_sequence_node_find_last (seq->node));

    while (!g_queue_is_empty (intervals))
    {
	RBSequenceNode *begin = g_queue_pop_head (intervals);
	RBSequenceNode *end   = g_queue_pop_head (intervals);
	
	if (f (begin, end, data))
	{
	    gint begin_pos = rb_sequence_node_get_pos (begin);
	    gint end_pos   = rb_sequence_node_get_pos (end);

	    if (end_pos - begin_pos > 1)
	    {
		RBSequenceNode *mid;
		gint mid_pos;

		mid_pos = begin_pos + (end_pos - begin_pos) / 2;
		mid = rb_sequence_node_find_by_pos (begin, mid_pos);

		g_queue_push_tail (intervals, begin);
		g_queue_push_tail (intervals, mid);

		g_queue_push_tail (intervals, mid);
		g_queue_push_tail (intervals, end);
	    }
	}
    }

    g_queue_free (intervals);
}



#if 0
/* aggregates */
void
rb_sequence_add_aggregate      (RBSequence               *seq,
			       const gchar             *aggregate,
			       GSequenceAggregateFunc   f,
			       gpointer                 data,
			       GDestroyNotify           destroy)
{
    /* FIXME */
}

void
rb_sequence_remove_aggregate   (RBSequence               *seq,
			       const gchar              aggregate)
{
    /* FIXME */

}

void
rb_sequence_set_aggregate_data (RBSequencePtr             ptr,
			       const gchar             *aggregate,
			       gpointer                 data)
{
    /* FIXME */
    
}

gpointer
rb_sequence_get_aggregate_data (RBSequencePtr             begin,
			       RBSequencePtr             end,
			       const gchar             *aggregate)
{
    g_assert_not_reached();
    return NULL;
}
#endif


/* Nodes
 */
static void
rb_sequence_node_update_fields (RBSequenceNode *node)
{
    g_assert (node != NULL);
    
    node->n_nodes = 1;
    
    if (node->left)
	node->n_nodes += node->left->n_nodes;

    if (node->right)
	node->n_nodes += node->right->n_nodes;

#if 0
    if (node->left || node->right)
	g_assert (node->n_nodes > 1);
#endif
}

#define NODE_LEFT_CHILD(n)  (((n)->parent) && ((n)->parent->left) == (n))
#define NODE_RIGHT_CHILD(n) (((n)->parent) && ((n)->parent->right) == (n))

static void
rb_sequence_node_rotate (RBSequenceNode *node)
{
    RBSequenceNode *tmp, *old;

    g_assert (node->parent);
    g_assert (node->parent != node);
    
    if (NODE_LEFT_CHILD (node))
    {
	/* rotate right */
	tmp = node->right;
	
	node->right = node->parent;
	node->parent = node->parent->parent;
	if (node->parent)
	{
	    if (node->parent->left == node->right)
		node->parent->left = node;
	    else
		node->parent->right = node;
	}
	
	g_assert (node->right);
	
	node->right->parent = node;
	node->right->left = tmp;
	
	if (node->right->left)
	    node->right->left->parent = node->right;
	
	old = node->right;
    }
    else
    {
	/* rotate left */
	tmp = node->left;
	
	node->left = node->parent;
	node->parent = node->parent->parent;
	if (node->parent)
	{
	    if (node->parent->right == node->left)
		node->parent->right = node;
	    else
		node->parent->left = node;
	}

	g_assert (node->left);
	
	node->left->parent = node;
	node->left->right = tmp;
	
	if (node->left->right)
	    node->left->right->parent = node->left;
	
	old = node->left;
    }
    
    rb_sequence_node_update_fields (old);
    rb_sequence_node_update_fields (node);
}

static RBSequenceNode *
splay (RBSequenceNode *node)
{
    while (node->parent)
    {
	if (!node->parent->parent)
	{
	    /* zig */
	    rb_sequence_node_rotate (node);
	}
	else if ((NODE_LEFT_CHILD (node) && NODE_LEFT_CHILD (node->parent)) ||
		 (NODE_RIGHT_CHILD (node) && NODE_RIGHT_CHILD (node->parent)))
	{
	    /* zig-zig */
	    rb_sequence_node_rotate (node->parent);
	    rb_sequence_node_rotate (node);
	}
	else
	{
	    /* zig-zag */
	    rb_sequence_node_rotate (node);
	    rb_sequence_node_rotate (node);
	}
    }

    return node;
}

static RBSequenceNode *
rb_sequence_node_new (gpointer          data)
{
    RBSequenceNode *node = g_new0 (RBSequenceNode, 1);

    node->parent = NULL;
    node->left = NULL;
    node->right = NULL;

    node->data = data;
    node->is_end = FALSE;
    node->n_nodes = 1;

    return node;
}

static RBSequenceNode *
find_min (RBSequenceNode *node)
{
    splay (node);

    while (node->left)
	node = node->left;
    
    return node;
}

static RBSequenceNode *
find_max (RBSequenceNode *node)
{
    splay (node);

    while (node->right)
	node = node->right;

    return node;
}

static RBSequenceNode *
rb_sequence_node_find_first   (RBSequenceNode    *node)
{
    return splay (find_min (node));
}

static RBSequenceNode *
rb_sequence_node_find_last    (RBSequenceNode    *node)
{
    return splay (find_max (node));
}

static gint
get_n_nodes (RBSequenceNode *node)
{
    if (node)
	return node->n_nodes;
    else
	return 0;
}

static RBSequenceNode *
rb_sequence_node_find_by_pos  (RBSequenceNode    *node,
			      gint              pos)
{
    gint i;

    g_assert (node != NULL);
    
    splay (node);
    
    while ((i = get_n_nodes (node->left)) != pos)
    {
	if (i < pos)
	{
	    node = node->right;
	    pos -= (i + 1);
	}
	else
	{
	    node = node->left;
	    g_assert (node->parent != NULL);
	}
    }

    return splay (node);
}

static RBSequenceNode *
rb_sequence_node_prev         (RBSequenceNode    *node)
{
    splay (node);

    if (node->left)
    {
	node = node->left;
	while (node->right)
	    node = node->right;
    }

    return splay (node);
}

static RBSequenceNode *
rb_sequence_node_next         (RBSequenceNode    *node)
{
    splay (node);

    if (node->right)
    {
	node = node->right;
	while (node->left)
	    node = node->left;
    }

    return splay (node);
}

static gint
rb_sequence_node_get_pos (RBSequenceNode    *node)
{
    splay (node);

    return get_n_nodes (node->left);
}

static RBSequence *
rb_sequence_node_get_sequence (RBSequenceNode    *node)
{
    splay (node);

    return node->sequence;
}

static RBSequenceNode *
rb_sequence_node_find_closest (RBSequenceNode    *node,
			      RBSequenceNode    *other,
			      GCompareDataFunc  cmp,
			      gpointer          data)
{
    RBSequenceNode *best;
    gint c;

    splay (node);
    
    do
    {
	best = node;

	if ((c = cmp (node, other, data)) != 0)
	{
	    if (c < 0)
		node = node->right;
	    else
		node = node->left;
	}
    }
    while (c != 0 && node != NULL);

    return best;
}

static void
rb_sequence_node_free         (RBSequenceNode    *node,
			      GDestroyNotify    destroy)
{
    /* FIXME:
     *
     * This is to avoid excessively deep recursions. A splay tree is not necessarily
     * balanced at all.
     *
     * I _think_ this is still linear in the number of nodes, but I'd like to
     * do something more efficient.
     */

    while (node)
    {
	RBSequenceNode *next;

	node = splay (find_min (node));
	next = node->right;
	if (next)
	    next->parent = NULL;

	if (destroy && !node->is_end)
	    destroy (node->data);
	g_free (node);
	
	node = next;
    }
}

#if 0
static gboolean
rb_sequence_node_is_singleton (RBSequenceNode    *node)
{
    splay (node);

    if (node->left || node->right)
	return FALSE;

    return TRUE;
}
#endif

static void
rb_sequence_node_split        (RBSequenceNode    *node,
			      RBSequenceNode   **left,
			      RBSequenceNode   **right)
{
    RBSequenceNode *left_tree;
    
    splay (node);

    left_tree = node->left;
    if (left_tree)
    {
	left_tree->parent = NULL;
	rb_sequence_node_update_fields (left_tree);
    }
    
    node->left = NULL;
    rb_sequence_node_update_fields (node);

    if (left)
	*left = left_tree;

    if (right)
	*right = node;
}

static void
rb_sequence_node_insert_before (RBSequenceNode *node,
			       RBSequenceNode *new)
{
    g_assert (node != NULL);
    g_assert (new != NULL);
    
    splay (node);

    new = splay (find_min (new));
    g_assert (new->left == NULL);

    if (node->left)
	node->left->parent = new;

    new->left = node->left;
    new->parent = node;

    node->left = new;

    rb_sequence_node_update_fields (new);
    rb_sequence_node_update_fields (node);
}

static gint
rb_sequence_node_get_length (RBSequenceNode    *node)
{
    g_assert (node != NULL);
    
    splay (node);
    return node->n_nodes;
}

static void
rb_sequence_node_remove        (RBSequenceNode *node)
{
    RBSequenceNode *right, *left;
    
    splay (node);

    left = node->left;
    right = node->right;

    node->left = node->right = NULL;

    if (right)
    {
	right->parent = NULL;
	
	right = rb_sequence_node_find_first (right);
	g_assert (right->left == NULL);
	
	right->left = left;
	if (left)
	{
	    left->parent = right;
	    rb_sequence_node_update_fields (right);
	}
    }
    else if (left)
	left->parent = NULL;
}

#if 0
/* debug func */
static gint
rb_sequence_node_calc_height (RBSequenceNode *node)
{
    /* breadth first traversal */
    gint height = 0;
    GQueue *nodes = g_queue_new ();

    g_queue_push_tail (nodes, node);

    while (!g_queue_is_empty (nodes))
    {
	GQueue *tmp = g_queue_new ();

	height++;
	while (!g_queue_is_empty (nodes))
	{
	    RBSequenceNode *node = g_queue_pop_head (nodes);
	    if (node->left)
		g_queue_push_tail (tmp, node->left);
	    if (node->right)
		g_queue_push_tail (tmp, node->right);
	}

	g_queue_free (nodes);
	
	nodes = tmp;
    }
    g_queue_free (nodes);

    return height;
}
#endif

static void
rb_sequence_node_insert_sorted (RBSequenceNode *node,
			       RBSequenceNode *new,
			       GCompareDataFunc cmp_func,
			       gpointer cmp_data)
{
    SortInfo info;
    RBSequenceNode *closest;
    info.cmp = cmp_func;
    info.data = cmp_data;
    
    closest =
	rb_sequence_node_find_closest (node, new, node_compare, &info);

    if (node_compare (new, closest, &info) > 0)
	closest = rb_sequence_node_next (closest);

    /* this can never fail since we have a bigger-than-everything
     * end-node
     */
    g_assert (node_compare (new, closest, &info) <= 0);
    rb_sequence_node_insert_before (closest, new);
}

static gint
rb_sequence_node_calc_height (RBSequenceNode *node)
{
  gint left_height;
  gint right_height;

  if (node)
  {
      left_height = 0;
      right_height = 0;

      if (node->left)
	left_height = rb_sequence_node_calc_height (node->left);

      if (node->right)
	right_height = rb_sequence_node_calc_height (node->right);

      return MAX (left_height, right_height) + 1;
  }

  return 0;
}

gint
rb_sequence_calc_tree_height   (RBSequence               *seq)
{
    RBSequenceNode *node = seq->node;
    gint r, l;
    while (node->parent)
	node = node->parent;

    if (node)
    {
	r = rb_sequence_node_calc_height (node->right);
	l = rb_sequence_node_calc_height (node->left);

	return MAX (r, l) + 1;
    }
    else
	return 0;
}

