#include "daemon.h"

static void
test_copy_attributes (void)
{
	GnomeKeyringAttributeList *attributes = gnome_keyring_attribute_list_new (), *copy;

	copy = gnome_keyring_attribute_list_copy (attributes);
	g_assert_cmpuint (copy->len, ==, 0);
	gnome_keyring_attribute_list_free (copy);

	gnome_keyring_attribute_list_append_string (attributes, "name", "value");
	copy = gnome_keyring_attribute_list_copy (attributes);
	gnome_keyring_attribute_list_free (attributes);
	g_assert_cmpuint (copy->len, ==, 1);
	g_assert_cmpstr (gnome_keyring_attribute_list_index (copy, 0).value.string, ==, "value");
	gnome_keyring_attribute_list_free (copy);
}

static void
test_copy_access (void)
{
	GnomeKeyringApplicationRef *application = gnome_keyring_application_ref_new ();
	GList *list, *copy;
	char *name;

	list = g_list_append (NULL, gnome_keyring_access_control_new (application, GNOME_KEYRING_ACCESS_READ));
	gnome_keyring_item_ac_set_display_name (list->data, "program");
	copy = gnome_keyring_acl_copy (list);
	gnome_keyring_acl_free (list);
	name = gnome_keyring_item_ac_get_display_name (copy->data);
	g_assert_cmpstr (name, ==, "program");
	g_free (name);
	g_assert_cmpint (gnome_keyring_item_ac_get_access_type (copy->data), ==, GNOME_KEYRING_ACCESS_READ);
	gnome_keyring_acl_free (copy);
	gnome_keyring_application_ref_free (application);
}

int
main (int argc, char *argv[])
{
	g_test_init (&argc, &argv, NULL);
	g_test_add_func ("/values/copy-attributes", test_copy_attributes);
	g_test_add_func ("/values/copy-access", test_copy_access);
	return g_test_run ();
}
