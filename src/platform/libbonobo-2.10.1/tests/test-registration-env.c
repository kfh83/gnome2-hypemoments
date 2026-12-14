/* Checks that the global registration environment separates servers with the same name. */
#include <libbonobo.h>

static const char iid [] = "OAFIID:Test_Registration_Env";

static void
set_environment (const char *name, const char *value, gboolean append)
{
	GSList *env = bonobo_activation_registration_env_set (NULL, name, value);

	bonobo_activation_registration_env_set_global (env, append);
	bonobo_activation_registration_env_free (env);
}

static Bonobo_RegistrationResult
register_server (CORBA_Object ref)
{
	CORBA_Object existing = CORBA_OBJECT_NIL;
	Bonobo_RegistrationResult result;

	result = bonobo_activation_register_active_server_ext (
		iid, ref, NULL, Bonobo_REGISTRATION_FLAG_NO_SERVERINFO, &existing, NULL);
	CORBA_Object_release (existing, NULL);

	return result;
}

int
main (int argc, char *argv [])
{
	BonoboObject *object;
	CORBA_Object ref;

	if (!bonobo_init (&argc, argv))
		g_error ("Can not bonobo_init");

	object = BONOBO_OBJECT (bonobo_event_source_new ());
	ref = BONOBO_OBJREF (object);

	set_environment ("DISPLAY", ":71", FALSE);
	g_assert_cmpint (register_server (ref), ==, Bonobo_ACTIVATION_REG_SUCCESS);
	g_assert_cmpint (register_server (ref), ==, Bonobo_ACTIVATION_REG_ALREADY_ACTIVE);

	set_environment ("DISPLAY", ":72", FALSE);
	g_assert_cmpint (register_server (ref), ==, Bonobo_ACTIVATION_REG_SUCCESS);
	bonobo_activation_active_server_unregister (iid, ref);

	/* An appended value leaves the first one in place. */
	set_environment ("DISPLAY", ":71", FALSE);
	set_environment ("LANG", "C", TRUE);
	g_assert_cmpint (register_server (ref), ==, Bonobo_ACTIVATION_REG_SUCCESS);
	bonobo_activation_active_server_unregister (iid, ref);

	set_environment ("DISPLAY", ":71", FALSE);
	bonobo_activation_active_server_unregister (iid, ref);
	bonobo_activation_registration_env_set_global (NULL, FALSE);
	bonobo_object_unref (object);

	return bonobo_debug_shutdown ();
}
