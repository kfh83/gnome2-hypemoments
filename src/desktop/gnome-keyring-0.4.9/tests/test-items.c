#include "daemon.h"

static GnomeKeyringAttributeList *
make_attributes (const char *text, guint32 number)
{
	GnomeKeyringAttributeList *attributes = gnome_keyring_attribute_list_new ();

	gnome_keyring_attribute_list_append_string (attributes, "text", text);
	gnome_keyring_attribute_list_append_uint32 (attributes, "number", number);
	return attributes;
}

static void
assert_attributes (guint32 id, const char *text, guint32 number)
{
	GnomeKeyringAttributeList *attributes;
	guint i;

	assert_result (gnome_keyring_item_get_attributes_sync ("session", id, &attributes), OK);
	g_assert_cmpuint (attributes->len, ==, 2);
	for (i = 0; i < attributes->len; i++) {
		const GnomeKeyringAttribute *attribute = &gnome_keyring_attribute_list_index (attributes, i);

		if (g_str_equal (attribute->name, "text")) {
			g_assert_cmpint (attribute->type, ==, GNOME_KEYRING_ATTRIBUTE_TYPE_STRING);
			g_assert_cmpstr (attribute->value.string, ==, text);
		} else {
			g_assert_cmpstr (attribute->name, ==, "number");
			g_assert_cmpint (attribute->type, ==, GNOME_KEYRING_ATTRIBUTE_TYPE_UINT32);
			g_assert_cmpuint (attribute->value.integer, ==, number);
		}
	}
	gnome_keyring_attribute_list_free (attributes);
}

static void
assert_info (guint32 id, GnomeKeyringItemType type, const char *name, const char *secret)
{
	GnomeKeyringItemInfo *info;
	char *text;

	assert_result (gnome_keyring_item_get_info_sync ("session", id, &info), OK);
	g_assert_cmpuint (gnome_keyring_item_info_get_type (info), ==, type);
	text = gnome_keyring_item_info_get_display_name (info);
	g_assert_cmpstr (text, ==, name);
	g_free (text);
	text = gnome_keyring_item_info_get_secret (info);
	g_assert_cmpstr (text, ==, secret);
	gnome_keyring_free_password (text);
	gnome_keyring_item_info_free (info);
}

static void
test_read (void)
{
	/* A text that looks like a number stays a text. */
	GnomeKeyringAttributeList *attributes = make_attributes ("42", G_MAXUINT32);
	GnomeKeyringItemType type;
	GList *ids;
	guint32 id;

	for (type = GNOME_KEYRING_ITEM_GENERIC_SECRET; type < GNOME_KEYRING_ITEM_LAST_TYPE; type++) {
		assert_result (gnome_keyring_item_create_sync ("session", type, "name", attributes, "secret", FALSE, &id), OK);
		assert_info (id, type, "name", "secret");
		assert_attributes (id, "42", G_MAXUINT32);

		assert_result (gnome_keyring_list_item_ids_sync ("session", &ids), OK);
		g_assert_nonnull (g_list_find (ids, GUINT_TO_POINTER (id)));
		g_list_free (ids);

		assert_result (gnome_keyring_item_delete_sync ("session", id), OK);
		assert_result (gnome_keyring_item_delete_sync ("session", id), DENIED);
	}
	gnome_keyring_attribute_list_free (attributes);
}

static void
test_change (void)
{
	GnomeKeyringAttributeList *attributes = make_attributes ("old", 1);
	GnomeKeyringItemInfo *info = gnome_keyring_item_info_new ();
	guint32 id;

	assert_result (gnome_keyring_item_create_sync ("session", GNOME_KEYRING_ITEM_NOTE, "name", attributes, "secret", FALSE, &id), OK);
	gnome_keyring_attribute_list_free (attributes);

	gnome_keyring_item_info_set_secret (info, "new secret");
	assert_result (gnome_keyring_item_set_info_sync ("session", id, info), OK);
	assert_info (id, GNOME_KEYRING_ITEM_NOTE, "name", "new secret");

	gnome_keyring_item_info_set_type (info, GNOME_KEYRING_ITEM_NETWORK_PASSWORD);
	gnome_keyring_item_info_set_display_name (info, "new name");
	assert_result (gnome_keyring_item_set_info_sync ("session", id, info), OK);
	assert_info (id, GNOME_KEYRING_ITEM_NETWORK_PASSWORD, "new name", "new secret");
	assert_attributes (id, "old", 1);
	gnome_keyring_item_info_free (info);

	attributes = make_attributes ("new", 2);
	assert_result (gnome_keyring_item_set_attributes_sync ("session", id, attributes), OK);
	gnome_keyring_attribute_list_free (attributes);
	assert_attributes (id, "new", 2);
	assert_info (id, GNOME_KEYRING_ITEM_NETWORK_PASSWORD, "new name", "new secret");
	assert_result (gnome_keyring_item_delete_sync ("session", id), OK);
}

static void
test_find (void)
{
	GnomeKeyringAttributeList *attributes = make_attributes ("find", 7);
	GnomeKeyringFound *found;
	GList *list;
	guint32 note, generic;

	assert_result (gnome_keyring_item_create_sync ("session", GNOME_KEYRING_ITEM_NOTE, "note", attributes, "note", FALSE, &note), OK);
	assert_result (gnome_keyring_item_create_sync ("session", GNOME_KEYRING_ITEM_GENERIC_SECRET, "generic", attributes, "generic", FALSE,
						       &generic), OK);
	gnome_keyring_attribute_list_free (attributes);

	/* Only items of the wanted type are found. */
	assert_result (gnome_keyring_find_itemsv_sync (GNOME_KEYRING_ITEM_NOTE, &list,
						       "text", GNOME_KEYRING_ATTRIBUTE_TYPE_STRING, "find",
						       "number", GNOME_KEYRING_ATTRIBUTE_TYPE_UINT32, (guint32) 7, NULL), OK);
	g_assert_cmpuint (g_list_length (list), ==, 1);
	found = list->data;
	g_assert_cmpstr (found->keyring, ==, "session");
	g_assert_cmpuint (found->item_id, ==, note);
	g_assert_cmpstr (found->secret, ==, "note");
	g_assert_cmpuint (found->attributes->len, ==, 2);
	gnome_keyring_found_list_free (list);

	assert_result (gnome_keyring_find_itemsv_sync (GNOME_KEYRING_ITEM_GENERIC_SECRET, &list,
						       "text", GNOME_KEYRING_ATTRIBUTE_TYPE_STRING, "find", NULL), OK);
	g_assert_cmpuint (g_list_length (list), ==, 1);
	g_assert_cmpuint (((GnomeKeyringFound *) list->data)->item_id, ==, generic);
	gnome_keyring_found_list_free (list);
}

static void
test_bad_arguments (void)
{
	GnomeKeyringAttributeList *attributes = make_attributes ("\377", 1);
	GList *list;
	guint32 id;

	assert_result (gnome_keyring_item_create_sync ("session", GNOME_KEYRING_ITEM_NOTE, "name", attributes, "secret", FALSE, &id), BAD_ARGUMENTS);
	g_assert_cmpuint (id, ==, 0);
	gnome_keyring_attribute_list_free (attributes);

	attributes = make_attributes ("text", 1);
	assert_result (gnome_keyring_item_create_sync ("session", GNOME_KEYRING_ITEM_NOTE, "name", attributes, "\377", FALSE, &id), BAD_ARGUMENTS);
	assert_result (gnome_keyring_item_create_sync ("session", GNOME_KEYRING_ITEM_NOTE, "name", attributes, NULL, FALSE, &id), BAD_ARGUMENTS);
	assert_result (gnome_keyring_item_create_sync ("session", GNOME_KEYRING_ITEM_LAST_TYPE, "name", attributes, "s", FALSE, &id), BAD_ARGUMENTS);
	assert_result (gnome_keyring_item_create_sync ("none", GNOME_KEYRING_ITEM_NOTE, "name", attributes, "s", FALSE, &id), NO_SUCH_KEYRING);
	gnome_keyring_attribute_list_free (attributes);

	assert_result (gnome_keyring_find_itemsv_sync (GNOME_KEYRING_ITEM_NOTE, &list, "name", 99, "value", NULL), BAD_ARGUMENTS);
	g_assert_null (list);
}

int
main (int argc, char *argv[])
{
	int status;

	g_test_init (&argc, &argv, NULL);
	test_bus_start ();
	test_daemon_start ();

	g_test_add_func ("/items/read", test_read);
	g_test_add_func ("/items/change", test_change);
	g_test_add_func ("/items/find", test_find);
	g_test_add_func ("/items/bad-arguments", test_bad_arguments);
	status = g_test_run ();

	test_daemon_stop ();
	test_bus_stop ();
	return status;
}
