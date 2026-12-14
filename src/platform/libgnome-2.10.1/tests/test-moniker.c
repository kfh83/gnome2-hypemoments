#include <gconf/gconf-client.h>
#include <libbonobo.h>
#include <libgnome/libgnome.h>

#define FOLDER "/apps/test-moniker"

static GConfClient *client;

static Bonobo_PropertyBag
get_bag (const char *name)
{
	CORBA_Environment ev;
	Bonobo_PropertyBag bag;

	CORBA_exception_init (&ev);
	bag = bonobo_get_object (name, "IDL:Bonobo/PropertyBag:1.0", &ev);
	g_assert_false (BONOBO_EX (&ev));
	g_assert_true (bag != CORBA_OBJECT_NIL);
	CORBA_exception_free (&ev);
	return bag;
}

static void
test_values (void)
{
	Bonobo_PropertyBag bag = get_bag ("config:" FOLDER);
	g_autofree char *text = NULL;

	bonobo_pbclient_set_string (bag, "string", "text", NULL);
	bonobo_pbclient_set_long (bag, "long", -5, NULL);
	bonobo_pbclient_set_double (bag, "double", 0.5, NULL);
	bonobo_pbclient_set_boolean (bag, "boolean", TRUE, NULL);

	text = bonobo_pbclient_get_string (bag, "string", NULL);
	g_assert_cmpstr (text, ==, "text");
	g_assert_cmpint (bonobo_pbclient_get_long (bag, "long", NULL), ==, -5);
	g_assert_cmpfloat (bonobo_pbclient_get_double (bag, "double", NULL), ==, 0.5);
	g_assert_true (bonobo_pbclient_get_boolean (bag, "boolean", NULL));

	bonobo_object_release_unref (bag, NULL);
}

static void
test_listing (void)
{
	Bonobo_PropertyBag bag = get_bag ("config:" FOLDER "/listing");
	Bonobo_KeyList *keys;
	Bonobo_PropertySet *values;
	CORBA_Environment ev;

	gconf_client_set_int (client, FOLDER "/listing/key", 3, NULL);
	CORBA_exception_init (&ev);

	keys = Bonobo_PropertyBag_getKeys (bag, "", &ev);
	g_assert_false (BONOBO_EX (&ev));
	g_assert_cmpuint (keys->_length, ==, 1);
	g_assert_cmpstr (keys->_buffer[0], ==, "key");
	CORBA_free (keys);

	values = Bonobo_PropertyBag_getValues (bag, "", &ev);
	g_assert_false (BONOBO_EX (&ev));
	g_assert_cmpuint (values->_length, ==, 1);
	g_assert_cmpstr (values->_buffer[0].name, ==, "key");
	g_assert_cmpint (BONOBO_ARG_GET_LONG (&values->_buffer[0].value), ==, 3);
	CORBA_free (values);

	CORBA_exception_free (&ev);
	bonobo_object_release_unref (bag, NULL);
}

static void
test_unset_key (void)
{
	Bonobo_PropertyBag bag = get_bag ("config:" FOLDER);
	CORBA_Environment ev;
	CORBA_TypeCode type;
	char *text;

	CORBA_exception_init (&ev);
	type = Bonobo_PropertyBag_getType (bag, "unset", &ev);
	g_assert_false (BONOBO_EX (&ev));
	g_assert_true (CORBA_TypeCode_equal (type, BONOBO_ARG_NULL, &ev));
	CORBA_Object_release ((CORBA_Object) type, &ev);

	text = Bonobo_PropertyBag_getDocTitle (bag, "unset", &ev);
	g_assert_false (BONOBO_EX (&ev));
	g_assert_cmpstr (text, ==, "");
	CORBA_free (text);

	CORBA_exception_free (&ev);
	bonobo_object_release_unref (bag, NULL);
}

static void
test_description (void)
{
	Bonobo_PropertyBag bag = get_bag ("config:" FOLDER);
	GConfSchema *schema = gconf_schema_new ();
	CORBA_Environment ev;
	char *text;

	CORBA_exception_init (&ev);
	gconf_schema_set_type (schema, GCONF_VALUE_INT);
	gconf_schema_set_short_desc (schema, "Short");
	gconf_schema_set_long_desc (schema, "Long");
	gconf_client_set_schema (client, "/schemas" FOLDER "/described", schema, NULL);
	gconf_schema_free (schema);
	gconf_engine_associate_schema (client->engine, FOLDER "/described", "/schemas" FOLDER "/described", NULL);

	text = Bonobo_PropertyBag_getDocTitle (bag, "described", &ev);
	g_assert_cmpstr (text, ==, "Short");
	CORBA_free (text);
	text = Bonobo_PropertyBag_getDoc (bag, "described", &ev);
	g_assert_cmpstr (text, ==, "Long");
	CORBA_free (text);
	CORBA_exception_free (&ev);
	bonobo_object_release_unref (bag, NULL);
}

static void
test_trailing_slash (void)
{
	Bonobo_PropertyBag bag = get_bag ("config:" FOLDER "/");

	gconf_client_set_int (client, FOLDER "/slash", 9, NULL);
	g_assert_cmpint (bonobo_pbclient_get_long (bag, "slash", NULL), ==, 9);
	bonobo_object_release_unref (bag, NULL);
}

static void
test_indirect (void)
{
	CORBA_Environment ev;
	Bonobo_PropertyBag bag;

	gconf_client_set_string (client, FOLDER "/moniker", "config:" FOLDER, NULL);
	gconf_client_set_int (client, FOLDER "/target", 6, NULL);
	bag = get_bag ("conf_indirect:" FOLDER "/moniker");
	g_assert_cmpint (bonobo_pbclient_get_long (bag, "target", NULL), ==, 6);
	bonobo_object_release_unref (bag, NULL);

	CORBA_exception_init (&ev);
	bag = bonobo_get_object ("conf_indirect:" FOLDER "/unset", "IDL:Bonobo/PropertyBag:1.0", &ev);
	g_assert_true (BONOBO_EX (&ev));
	g_assert_true (bag == CORBA_OBJECT_NIL);
	CORBA_exception_free (&ev);
}

int
main (int argc, char **argv)
{
	GnomeProgram *program;
	int result;

	g_test_init (&argc, &argv, NULL);
	program = gnome_program_init ("test-moniker", "1", GNOME_BONOBO_MODULE, argc, argv, NULL);
	client = gconf_client_get_default ();

	g_test_add_func ("/moniker/values", test_values);
	g_test_add_func ("/moniker/listing", test_listing);
	g_test_add_func ("/moniker/unset-key", test_unset_key);
	g_test_add_func ("/moniker/description", test_description);
	g_test_add_func ("/moniker/trailing-slash", test_trailing_slash);
	g_test_add_func ("/moniker/indirect", test_indirect);
	result = g_test_run ();

	g_object_unref (client);
	g_object_unref (program);
	/* The bonobo module and gnome-vfs have both started bonobo. */
	bonobo_debug_shutdown ();
	g_assert_cmpint (bonobo_debug_shutdown (), ==, 0);
	return result;
}
