#include "daemon.h"

#define FIND(user, server, port, list) gnome_keyring_find_network_password_sync (user, NULL, server, NULL, NULL, NULL, port, list)

static guint32
store (const char *user, const char *server, guint32 port, const char *password)
{
	guint32 id;

	assert_result (gnome_keyring_set_network_password_sync ("session", user, NULL, server, NULL, "ftp", NULL, port, password, &id), OK);
	g_assert_cmpuint (id, !=, 0);
	return id;
}

static void
test_all_fields (void)
{
	GList *list;
	GnomeKeyringNetworkPasswordData *data;
	guint32 id;

	assert_result (gnome_keyring_set_network_password_sync ("session", "user", "domain", "full", "object", "http", "basic", 8080,
								"p\303\244ss", &id), OK);
	assert_result (gnome_keyring_find_network_password_sync ("user", "domain", "full", "object", "http", "basic", 8080, &list), OK);
	g_assert_cmpuint (g_list_length (list), ==, 1);
	data = list->data;
	g_assert_cmpstr (data->keyring, ==, "session");
	g_assert_cmpuint (data->item_id, ==, id);
	g_assert_cmpstr (data->user, ==, "user");
	g_assert_cmpstr (data->domain, ==, "domain");
	g_assert_cmpstr (data->server, ==, "full");
	g_assert_cmpstr (data->object, ==, "object");
	g_assert_cmpstr (data->protocol, ==, "http");
	g_assert_cmpstr (data->authtype, ==, "basic");
	g_assert_cmpuint (data->port, ==, 8080);
	g_assert_cmpstr (data->password, ==, "p\303\244ss");
	gnome_keyring_network_password_list_free (list);

	assert_result (FIND ("user", "full", 8081, &list), DENIED);
	g_assert_null (list);
}

/* A password for a server must not replace the one that a certain user has there. */
static void
test_update (void)
{
	GList *list;
	guint32 with_user, without_user;

	with_user = store ("ann", "shared", 21, "ann's");
	without_user = store (NULL, "shared", 0, "first");
	g_assert_cmpuint (with_user, !=, without_user);
	g_assert_cmpuint (store (NULL, "shared", 0, "second"), ==, without_user);

	assert_result (FIND ("ann", "shared", 0, &list), OK);
	g_assert_cmpstr (((GnomeKeyringNetworkPasswordData *) list->data)->password, ==, "ann's");
	gnome_keyring_network_password_list_free (list);

	/* The closest match comes first. */
	assert_result (FIND (NULL, "shared", 0, &list), OK);
	g_assert_cmpuint (g_list_length (list), ==, 2);
	g_assert_cmpstr (((GnomeKeyringNetworkPasswordData *) list->data)->password, ==, "second");
	g_assert_cmpstr (((GnomeKeyringNetworkPasswordData *) list->next->data)->password, ==, "ann's");
	gnome_keyring_network_password_list_free (list);
}

int
main (int argc, char *argv[])
{
	int status;

	g_test_init (&argc, &argv, NULL);
	test_bus_start ();
	test_daemon_start ();

	g_test_add_func ("/network/all-fields", test_all_fields);
	g_test_add_func ("/network/update", test_update);
	status = g_test_run ();

	test_daemon_stop ();
	test_bus_stop ();
	return status;
}
