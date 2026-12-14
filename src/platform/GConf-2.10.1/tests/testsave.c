/* Checks that a backend reports a failed save, keeps the change, and saves it once there is space again. */

#include <gconf/gconf-internals.h>
#include <gconf/gconf-backend.h>
#include <gconf/gconf-schema.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>

#define KEY "/testing/save/schema"

static void
set_file_size_limit (rlim_t size)
{
  struct rlimit limit;

  if (getrlimit (RLIMIT_FSIZE, &limit) < 0)
    g_error ("getrlimit failed");
  limit.rlim_cur = MIN (size, limit.rlim_max);
  if (setrlimit (RLIMIT_FSIZE, &limit) < 0)
    g_error ("setrlimit failed");
}

static GConfSources*
open_sources (const char *address)
{
  GError *error = NULL;
  GConfSource *source = gconf_resolve_address (address, &error);

  if (source == NULL)
    g_error ("could not open %s: %s", address, error->message);
  return gconf_sources_new_from_source (source);
}

static void
set_description (GConfSources *sources, gsize length)
{
  GError *error = NULL;
  GConfSchema *schema = gconf_schema_new ();
  GConfValue *value = gconf_value_new (GCONF_VALUE_SCHEMA);
  char *description = g_strnfill (length, 'x');

  gconf_schema_set_type (schema, GCONF_VALUE_INT);
  gconf_schema_set_locale (schema, "C");
  gconf_schema_set_long_desc (schema, description);
  gconf_value_set_schema_nocopy (value, schema);
  gconf_sources_set_value (sources, KEY, value, NULL, &error);
  g_assert_no_error (error);

  gconf_value_free (value);
  g_free (description);
}

static int
check_saved_description (const char *address, gsize length)
{
  static const char *locales[] = { "C", NULL };
  GError *error = NULL;
  GConfSources *sources = open_sources (address);
  GConfValue *value = gconf_sources_query_value (sources, KEY, locales, TRUE, NULL, NULL, NULL, &error);

  g_assert_no_error (error);
  g_assert_nonnull (value);
  g_assert_cmpuint (strlen (gconf_schema_get_long_desc (gconf_value_get_schema (value))), ==, length);

  gconf_value_free (value);
  gconf_sources_free (sources);
  return 0;
}

/* Backends share loaded data within a process, so a new one reads the files. */
static void
check_description (char *program, char *address, gsize length)
{
  GError *error = NULL;
  char *length_text = g_strdup_printf ("%" G_GSIZE_FORMAT, length);
  char *argv[] = { program, address, length_text, NULL };
  int status;

  g_spawn_sync (NULL, argv, NULL, G_SPAWN_CHILD_INHERITS_STDERR, NULL, NULL, NULL, NULL, &status, &error);
  g_assert_no_error (error);
  g_assert_cmpint (status, ==, 0);
  g_free (length_text);

  char *root = gconf_address_resource (address);
  char *filename = g_strconcat (root, "/testing/save/%gconf.xml", NULL);
  char *contents;

  g_file_get_contents (filename, &contents, NULL, &error);
  g_assert_no_error (error);
  g_assert_true (g_str_has_suffix (contents, "</gconf>\n"));
  g_free (contents);
  g_free (filename);
  g_free (root);
}

int
main (int argc, char **argv)
{
  GError *error = NULL;
  GConfSources *sources;

  if (argc != 2 && argc != 3)
    {
      g_printerr ("Must specify a config source address on the command line\n");
      return 1;
    }

  if (argc == 3)
    return check_saved_description (argv[1], strtoul (argv[2], NULL, 10));

  signal (SIGXFSZ, SIG_IGN);
  sources = open_sources (argv[1]);

  set_description (sources, 100);
  g_assert_true (gconf_sources_sync_all (sources, &error));
  g_assert_no_error (error);
  check_description (argv[0], argv[1], 100);

  set_description (sources, 50000);
  set_file_size_limit (20000);
  g_assert_false (gconf_sources_sync_all (sources, &error));
  g_assert_nonnull (error);
  g_clear_error (&error);
  set_file_size_limit (RLIM_INFINITY);
  check_description (argv[0], argv[1], 100);

  /* This file is shorter than what the failed save left behind. */
  set_description (sources, 200);
  g_assert_true (gconf_sources_sync_all (sources, &error));
  g_assert_no_error (error);
  check_description (argv[0], argv[1], 200);

  gconf_sources_free (sources);
  return 0;
}
