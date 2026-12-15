#include <config.h>
#include <glib.h>
#include <libbonobo.h>
#include <gnome-speech/gnome-speech.h>

static gdouble last_rate = 0.0;

static gboolean
test_set_rate (Speaker *s,
	       gdouble new_value)
{
	last_rate = new_value;
	return TRUE;
}

int
main (int argc, char **argv)
{
	Speaker *speaker;
	GNOME_Speech_Speaker corba_speaker;
	CORBA_Environment ev;
	CORBA_string desc;

	g_assert_true (bonobo_init (&argc, argv));

	g_assert_cmpuint (SPEAKER_TYPE, !=, 0);
	speaker = g_object_new (SPEAKER_TYPE, NULL);
	g_assert_nonnull (speaker);
	g_assert_true (IS_SPEAKER (speaker));

	speaker_add_parameter (speaker, "rate", 50.0, 200.0, 400.0, test_set_rate);
	g_assert_true (speaker_needs_parameter_refresh (speaker));
	g_assert_true (speaker_set_parameter (speaker, "rate", 180.0));
	g_assert_false (speaker_set_parameter (speaker, "rate", 500.0));
	g_assert_true (speaker_refresh_parameters (speaker));
	g_assert_false (speaker_needs_parameter_refresh (speaker));
	g_assert_cmpfloat (last_rate, ==, 180.0);

	/* Verify case-insensitive parameter lookup */
	g_assert_true (speaker_set_parameter (speaker, "RATE", 220.0));

	/* Verify CORBA parameter value and description queries */
	corba_speaker = bonobo_object_corba_objref (BONOBO_OBJECT (speaker));
	CORBA_exception_init (&ev);
	g_assert_cmpfloat (GNOME_Speech_Speaker_getParameterValue (corba_speaker, "rate", &ev), ==, 220.0);
	g_assert_false (BONOBO_EX (&ev));

	speaker_add_parameter_value_description (speaker, "rate", 100.0, "slow");
	desc = GNOME_Speech_Speaker_getParameterValueDescription (corba_speaker, "rate", 100.0, &ev);
	g_assert_false (BONOBO_EX (&ev));
	g_assert_cmpstr (desc, ==, "slow");
	CORBA_free (desc);

	/* Unmatched value must return empty string, not the last description */
	desc = GNOME_Speech_Speaker_getParameterValueDescription (corba_speaker, "rate", 999.0, &ev);
	g_assert_false (BONOBO_EX (&ev));
	g_assert_cmpstr (desc, ==, "");
	CORBA_free (desc);

	CORBA_exception_free (&ev);
	bonobo_object_unref (BONOBO_OBJECT (speaker));

	return bonobo_debug_shutdown ();
}
