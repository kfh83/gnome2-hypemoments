#include <config.h>
#include <gtk/gtk.h>
#include <gconf/gconf-client.h>
#include "gconf-tree-model.h"
#include "gconf-list-model.h"
#include "gconf-cell-renderer.h"
#include "gconf-util.h"

int
main (int argc, char **argv)
{
	GtkTreeModel *tree;
	GtkTreeModel *list;
	GtkCellRenderer *cell;
	GConfClient *client;
	GError *error = NULL;

	gtk_init (&argc, &argv);

	client = gconf_client_get_default ();
	g_assert (client != NULL);

	g_assert (gconf_client_set_string (client, "/apps/gconf-editor-test/key", "hello", &error));
	g_assert_no_error (error);

	tree = gconf_tree_model_new ();
	g_assert (GCONF_IS_TREE_MODEL (tree));
	gconf_tree_model_set_client (GCONF_TREE_MODEL (tree), client);
	g_object_unref (tree);

	list = gconf_list_model_new ();
	g_assert (GCONF_IS_LIST_MODEL (list));
	gconf_list_model_set_client (GCONF_LIST_MODEL (list), client);
	gconf_list_model_set_root_path (GCONF_LIST_MODEL (list), "/apps/gconf-editor-test");
	g_object_unref (list);

	cell = gconf_cell_renderer_new ();
	g_assert (GCONF_IS_CELL_RENDERER (cell));
	g_object_ref_sink (cell);
	g_object_unref (cell);

	g_object_unref (client);
	return 0;
}
