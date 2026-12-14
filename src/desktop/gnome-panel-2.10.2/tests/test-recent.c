/* The list of recent files in the private home folder */
#include <libgnomevfs/gnome-vfs.h>
#include <string.h>
#include "egg-recent-model.h"

#define ITEM(uri, time, more) "<RecentItem><URI>" uri "</URI><Mime-Type>text/plain</Mime-Type><Timestamp>" time "</Timestamp>" more "</RecentItem>"

static char *path;

/* Returns the addresses in the list, separated by spaces, when the file holds the items. */
static char *
list_of (const char *items, EggRecentModelSort sort)
{
	g_autofree char *text = g_strconcat ("<?xml version=\"1.0\"?>\n<RecentFiles>", items, "</RecentFiles>", NULL);
	EggRecentModel *model;
	GString *uris = g_string_new (NULL);
	GList *list;

	g_assert_true (g_file_set_contents (path, text, -1, NULL));
	model = egg_recent_model_new (sort);
	list = egg_recent_model_get_list (model);
	for (GList *l = list; l; l = l->next)
		g_string_append_printf (uris, "%s%s", l == list ? "" : " ", egg_recent_item_peek_uri (l->data));
	g_list_free_full (list, (GDestroyNotify) egg_recent_item_unref);
	g_object_unref (model);
	return g_string_free (uris, FALSE);
}

static void
test_order (void)
{
	const char *items = ITEM ("file:///b", "20", "") ITEM ("file:///c", "30", "") ITEM ("file:///a", "10", "")
		/* after the year 2038 */
		ITEM ("file:///d", "5000000000", "");
	g_autofree char *newest_first = list_of (items, EGG_RECENT_MODEL_SORT_MRU);
	g_autofree char *oldest_first = list_of (items, EGG_RECENT_MODEL_SORT_LRU);

	g_assert_cmpstr (newest_first, ==, "file:///d file:///c file:///b file:///a");
	g_assert_cmpstr (oldest_first, ==, "file:///a file:///b file:///c file:///d");
}

static void
test_private (void)
{
	g_autofree char *some = list_of (ITEM ("file:///a", "10", "<Private/><Groups><Group>G</Group></Groups>")
	                                 ITEM ("file:///b", "20", ""), EGG_RECENT_MODEL_SORT_MRU);
	g_autofree char *all = list_of (ITEM ("file:///a", "10", "<Private/><Groups><Group>G</Group></Groups>"),
	                                EGG_RECENT_MODEL_SORT_MRU);

	g_assert_cmpstr (some, ==, "file:///b");
	g_assert_cmpstr (all, ==, "");
}

/* Elements outside an item are skipped, and so is an item without an address. */
static void
test_bad_file (void)
{
	g_autofree char *uris = NULL;

	uris = list_of ("<URI>file:///x</URI><Private/><Timestamp>1</Timestamp>" ITEM ("file:///a", "10", "<New>x</New>"),
	                EGG_RECENT_MODEL_SORT_MRU);
	g_assert_cmpstr (uris, ==, "file:///a");
	g_free (uris);

	g_test_expect_message (NULL, G_LOG_LEVEL_WARNING, "Recent item without a URI");
	uris = list_of ("<RecentItem/>" ITEM ("file:///a", "10", ""), EGG_RECENT_MODEL_SORT_MRU);
	g_test_assert_expected_messages ();
	g_assert_cmpstr (uris, ==, "file:///a");
	g_free (uris);

	g_test_expect_message (NULL, G_LOG_LEVEL_WARNING, "Error in parse*");
	uris = list_of (ITEM ("file:///a", "10", "") "<Recent", EGG_RECENT_MODEL_SORT_MRU);
	g_test_assert_expected_messages ();
	g_assert_cmpstr (uris, ==, "file:///a");
}

static void
test_change (void)
{
	EggRecentModel *model;
	g_autofree char *text = NULL;
	GList *list;

	g_assert_true (g_file_set_contents (path, "", 0, NULL));
	model = egg_recent_model_new (EGG_RECENT_MODEL_SORT_MRU);
	g_assert_true (egg_recent_model_add (model, "file:///a"));
	g_assert_true (egg_recent_model_add (model, "file:///a%20long%20name"));
	g_assert_true (egg_recent_model_add (model, "file:///a"));
	list = egg_recent_model_get_list (model);
	g_assert_cmpuint (g_list_length (list), ==, 2);
	g_list_free_full (list, (GDestroyNotify) egg_recent_item_unref);

	/* The file gets shorter. */
	g_assert_true (egg_recent_model_delete (model, "file:///a%20long%20name"));
	g_assert_false (egg_recent_model_delete (model, "file:///other"));
	g_assert_true (g_file_get_contents (path, &text, NULL, NULL));
	g_assert_null (strstr (text, "long"));
	g_assert_true (g_str_has_suffix (text, "</RecentFiles>"));

	egg_recent_model_clear (model);
	g_assert_null (egg_recent_model_get_list (model));
	g_object_unref (model);
}

int
main (int argc, char **argv)
{
	int result;

	g_test_init (&argc, &argv, NULL);
	g_assert_true (gnome_vfs_init ());
	path = g_build_filename (g_get_home_dir (), ".recently-used", NULL);

	g_test_add_func ("/recent/order", test_order);
	g_test_add_func ("/recent/private", test_private);
	g_test_add_func ("/recent/bad-file", test_bad_file);
	g_test_add_func ("/recent/change", test_change);
	result = g_test_run ();
	g_free (path);
	gnome_vfs_shutdown ();
	return result;
}
