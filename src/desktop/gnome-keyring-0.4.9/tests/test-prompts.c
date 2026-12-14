#include <gmodule.h>

#include "daemon.h"

/* The service shows its prompts through the gcr library, which has a stand-in for the user. gcr isn't a build dependency,
   so the test looks for the functions in the library that the service itself uses. */
static const char *(*prompter_start) (void);
static void (*prompter_stop) (void);
static void (*expect_password_ok) (const char *password, const char *first_property, ...);
static void (*expect_password_cancel) (void);

static gboolean
load_prompter (void)
{
	GModule *library = g_module_open ("libgcr-base-3.so.1", G_MODULE_BIND_LAZY);

	return library != NULL &&
	       g_module_symbol (library, "gcr_mock_prompter_start", (gpointer *) &prompter_start) &&
	       g_module_symbol (library, "gcr_mock_prompter_stop", (gpointer *) &prompter_stop) &&
	       g_module_symbol (library, "gcr_mock_prompter_expect_password_ok", (gpointer *) &expect_password_ok) &&
	       g_module_symbol (library, "gcr_mock_prompter_expect_password_cancel", (gpointer *) &expect_password_cancel);
}

static guint32
store (const char *keyring, const char *server, const char *password, GnomeKeyringResult expected)
{
	guint32 id;

	g_assert_cmpint (gnome_keyring_set_network_password_sync (keyring, NULL, NULL, server, NULL, NULL, NULL, 80, password, &id), ==, expected);
	return id;
}

static void
assert_found (const char *server, const char *password)
{
	GList *list;

	assert_result (gnome_keyring_find_network_password_sync (NULL, NULL, server, NULL, NULL, NULL, 80, &list), OK);
	g_assert_cmpuint (g_list_length (list), ==, 1);
	g_assert_cmpstr (((GnomeKeyringNetworkPasswordData *) list->data)->server, ==, server);
	g_assert_cmpstr (((GnomeKeyringNetworkPasswordData *) list->data)->password, ==, password);
	gnome_keyring_network_password_list_free (list);
}

/* After a restart the service knows only hashes of the attributes until the keyring is unlocked. */
static void
test_find_in_locked (void)
{
	GnomeKeyringItemInfo *info;
	GnomeKeyringAttributeList *attributes;
	GList *list;
	guint32 id;

	assert_result (gnome_keyring_create_sync ("ring", "ring password"), OK);
	id = store ("ring", "server", "secret", GNOME_KEYRING_RESULT_OK);
	test_daemon_stop ();
	test_daemon_start ();

	expect_password_cancel ();
	assert_result (gnome_keyring_find_network_password_sync (NULL, NULL, "server", NULL, NULL, NULL, 80, &list), DENIED);
	g_assert_null (list);

	expect_password_ok ("ring password", NULL);
	assert_found ("server", "secret");

	assert_result (gnome_keyring_lock_sync ("ring"), OK);
	expect_password_ok ("ring password", NULL);
	assert_result (gnome_keyring_item_get_info_sync ("ring", id, &info), OK);
	gnome_keyring_item_info_free (info);

	test_daemon_stop ();
	test_daemon_start ();
	expect_password_ok ("ring password", NULL);
	assert_result (gnome_keyring_item_get_attributes_sync ("ring", id, &attributes), OK);
	g_assert_cmpuint (attributes->len, ==, 2);
	gnome_keyring_attribute_list_free (attributes);

	/* An item of another type asks for nothing. */
	assert_result (gnome_keyring_lock_sync ("ring"), OK);
	assert_result (gnome_keyring_find_itemsv_sync (GNOME_KEYRING_ITEM_NOTE, &list,
						       "server", GNOME_KEYRING_ATTRIBUTE_TYPE_STRING, "server", NULL), DENIED);
}

static void
test_update_locked (void)
{
	guint32 id;

	assert_result (gnome_keyring_lock_sync ("ring"), OK);
	expect_password_ok ("ring password", NULL);
	id = store ("ring", "server", "new secret", GNOME_KEYRING_RESULT_OK);
	assert_found ("server", "new secret");
	g_assert_cmpuint (id, !=, 0);
}

static void
test_new_default (void)
{
	char *name;

	assert_result (gnome_keyring_set_default_keyring_sync (NULL), OK);
	expect_password_cancel ();
	store (NULL, "first", "secret", GNOME_KEYRING_RESULT_DENIED);

	expect_password_ok ("new password", NULL);
	store (NULL, "first", "secret", GNOME_KEYRING_RESULT_OK);
	assert_found ("first", "secret");
	assert_result (gnome_keyring_get_default_keyring_sync (&name), OK);
	g_assert_cmpstr (name, ==, "default");
	g_free (name);

	expect_password_ok ("another password", NULL);
	assert_result (gnome_keyring_create_sync ("asked", NULL), OK);
	assert_result (gnome_keyring_lock_sync ("asked"), OK);
	expect_password_ok ("another password", NULL);
	assert_result (gnome_keyring_unlock_sync ("asked", NULL), OK);
}

int
main (int argc, char *argv[])
{
	int status;

	g_test_init (&argc, &argv, NULL);
	if (!load_prompter ()) {
		g_print ("1..0 # SKIP gcr's stand-in for the user isn't installed\n");
		return 0;
	}

	test_bus_start ();
	g_setenv ("GNOME_KEYRING_TEST_PROMPTER", prompter_start (), TRUE);
	test_daemon_start ();

	g_test_add_func ("/prompts/find-in-locked", test_find_in_locked);
	g_test_add_func ("/prompts/update-locked", test_update_locked);
	g_test_add_func ("/prompts/new-default", test_new_default);
	status = g_test_run ();

	prompter_stop ();
	test_daemon_stop ();
	test_bus_stop ();
	return status;
}
