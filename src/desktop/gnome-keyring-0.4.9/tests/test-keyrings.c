#include "daemon.h"

static gboolean
has_keyring (const char *name)
{
	GList *names;
	gboolean found;

	assert_result (gnome_keyring_list_keyring_names_sync (&names), OK);
	found = g_list_find_custom (names, name, (GCompareFunc) g_strcmp0) != NULL;
	g_list_free_full (names, g_free);
	return found;
}

static gboolean
is_locked (const char *name)
{
	GnomeKeyringInfo *info;
	gboolean locked;

	assert_result (gnome_keyring_get_info_sync (name, &info), OK);
	locked = gnome_keyring_info_get_is_locked (info);
	gnome_keyring_info_free (info);
	return locked;
}

static void
test_no_service (void)
{
	GList *names;

	g_assert_false (gnome_keyring_is_available ());
	assert_result (gnome_keyring_list_keyring_names_sync (&names), NO_KEYRING_DAEMON);
	g_assert_null (names);
}

static void
test_create_and_delete (void)
{
	g_assert_true (gnome_keyring_is_available ());

	assert_result (gnome_keyring_create_sync (NULL, "password"), BAD_ARGUMENTS);
	assert_result (gnome_keyring_create_sync ("work", "password"), OK);
	assert_result (gnome_keyring_create_sync ("work", "password"), ALREADY_EXISTS);
	g_assert_true (has_keyring ("work"));
	g_assert_true (has_keyring ("login"));
	g_assert_true (has_keyring ("session"));

	assert_result (gnome_keyring_delete_sync ("work"), OK);
	g_assert_false (has_keyring ("work"));
	assert_result (gnome_keyring_delete_sync ("work"), NO_SUCH_KEYRING);
	assert_result (gnome_keyring_delete_sync (NULL), BAD_ARGUMENTS);
}

/* The service stores these under another name. */
static void
test_name_with_space (void)
{
	guint32 id;
	GnomeKeyringAttributeList *attributes = gnome_keyring_attribute_list_new ();

	assert_result (gnome_keyring_create_sync ("my r\303\255ng", "password"), OK);
	assert_result (gnome_keyring_create_sync ("my r\303\255ng", "password"), ALREADY_EXISTS);
	assert_result (gnome_keyring_item_create_sync ("my r\303\255ng", GNOME_KEYRING_ITEM_NOTE, "note", attributes, "text", FALSE, &id), OK);
	assert_result (gnome_keyring_item_delete_sync ("my r\303\255ng", id), OK);
	assert_result (gnome_keyring_delete_sync ("my r\303\255ng"), OK);
	gnome_keyring_attribute_list_free (attributes);
}

static void
test_lock (void)
{
	assert_result (gnome_keyring_create_sync ("safe", "right"), OK);
	g_assert_false (is_locked ("safe"));
	assert_result (gnome_keyring_unlock_sync ("safe", "right"), ALREADY_UNLOCKED);

	assert_result (gnome_keyring_lock_sync ("safe"), OK);
	g_assert_true (is_locked ("safe"));
	assert_result (gnome_keyring_unlock_sync ("safe", "wrong"), DENIED);
	g_assert_true (is_locked ("safe"));
	assert_result (gnome_keyring_unlock_sync ("safe", "right"), OK);
	g_assert_false (is_locked ("safe"));

	assert_result (gnome_keyring_lock_all_sync (), OK);
	g_assert_true (is_locked ("safe"));
	g_assert_true (is_locked ("login"));
	g_assert_false (is_locked ("session"));

	assert_result (gnome_keyring_lock_sync ("none"), NO_SUCH_KEYRING);
	assert_result (gnome_keyring_unlock_sync ("none", "right"), NO_SUCH_KEYRING);
}

static void
test_default (void)
{
	char *name;

	assert_result (gnome_keyring_create_sync ("other", "password"), OK);
	assert_result (gnome_keyring_set_default_keyring_sync ("other"), OK);
	assert_result (gnome_keyring_get_default_keyring_sync (&name), OK);
	g_assert_cmpstr (name, ==, "other");
	g_free (name);

	assert_result (gnome_keyring_set_default_keyring_sync ("none"), NO_SUCH_KEYRING);

	assert_result (gnome_keyring_set_default_keyring_sync (NULL), OK);
	assert_result (gnome_keyring_get_default_keyring_sync (&name), OK);
	g_assert_null (name);
	assert_result (gnome_keyring_lock_sync (NULL), NO_SUCH_KEYRING);
}

/* A program that waits for a reply doesn't run its main loop, so it can't hear that the service went away. */
static void
test_restarted_service (void)
{
	test_daemon_stop ();
	test_daemon_start ();

	assert_result (gnome_keyring_unlock_sync ("safe", "right"), OK);
}

int
main (int argc, char *argv[])
{
	int status;

	g_test_init (&argc, &argv, NULL);
	test_bus_start ();
	test_no_service ();
	test_daemon_start ();

	g_test_add_func ("/keyrings/create-and-delete", test_create_and_delete);
	g_test_add_func ("/keyrings/name-with-space", test_name_with_space);
	g_test_add_func ("/keyrings/lock", test_lock);
	g_test_add_func ("/keyrings/default", test_default);
	g_test_add_func ("/keyrings/restarted-service", test_restarted_service);
	status = g_test_run ();

	test_daemon_stop ();
	test_bus_stop ();
	return status;
}
