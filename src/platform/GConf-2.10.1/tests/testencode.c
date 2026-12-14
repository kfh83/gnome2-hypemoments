/* GConf
 * Copyright (C) 1999, 2000 Red Hat Inc.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library; if not, write to the
 * Free Software Foundation, Inc., 59 Temple Place - Suite 330,
 * Boston, MA 02111-1307, USA.
 */

#include <gconf/gconf.h>
#include <gconf/gconf-changeset.h>
#include <gconf/gconf-internals.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <math.h>
#include <locale.h>

static void
check(gboolean condition, const gchar* fmt, ...)
{
  va_list args;
  gchar* description;
  
  va_start (args, fmt);
  description = g_strdup_vprintf(fmt, args);
  va_end (args);
  
  if (condition)
    {
      printf(".");
      fflush(stdout);
    }
  else
    {
      fprintf(stderr, "\n*** FAILED: %s\n", description);
      exit(1);
    }
  
  g_free(description);
}

static const gchar*
quote_success_tests[] = {
  "sd;kjapoirgupoi4ut349u3940 u09ujt l;k234jtop ub0[t9\"\"\"\"\"\"\"\"\"\"\"\"\"\"\" \"\"\" \"\" \\\\\\d \\sdf \\d \\\\\f \\\\\\f\\\\g a|\"\\|'|'|'|\"|\"|\"|\"|\"|\"|\"|\"|\"|\"|'|'|\"|\"|\"|\"|\"|\"\\""\\\"|\\||||||||\\\\\\\\\\||\"|\"|\"|\"|\"\"\"\"\"\"\"\"\"\\||||||||||||\"\"\"\"\"\"|\"|\"\\\"|\"|\"|\\\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"||\"\"\"\"\"\"\"\"|||\\\\\\\\\\\\\\\\\\||\\\\\"\"\"||\\\\|\"|\"",
  "\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"",
  "\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\",
  "''''''''''''''''''''''''''''''''''",
  ",,,,,,,,,,,,,,,,,,,,,,,,,",
  ",\"\\dfkljs;kldjg",
  "",
  " ",
  "\"",
  "\\",
  "\\\\",
  "\"\"",
  NULL
};

static const gchar*
unquote_shouldfail_tests[] = {
  "blah blah blah blah \"", /* no start quote */
  "\"blah blah blah blah", /* no end quote */
  NULL
};

static void
check_quoting(void)
{
  const gchar** testp;

  testp = quote_success_tests;

  while (*testp)
    {
      gchar* quoted;
      gchar* unquoted;
      const gchar* end;
      GError* error = NULL;
      
      quoted = gconf_quote_string(*testp);

      unquoted = gconf_unquote_string(quoted, &end, &error);

      check (error == NULL,
             "error parsing quoted string: %s",
             error ? error->message : "<NULL>");
      
      check (strcmp(*testp, unquoted) == 0,
             "Original: `%s'\nUnquoted: `%s'\nNot equal?",
             *testp, unquoted);

      check (*end == '\0',
             "Entire string not unquoted?\nOriginal: `%s'\nQuoted: `%s'\nUnquoted: `%s'\nLeftover: `%s\n",
             *testp, quoted, unquoted, end);
      
      g_free(quoted);
      g_free(unquoted);

      ++testp;
    }

  for (testp = unquote_shouldfail_tests; *testp; testp++)
    {
      const gchar* end;
      GError* error = NULL;

      g_free(gconf_unquote_string(*testp, &end, &error));
      check (error != NULL, "unquoting `%s' should have failed", *testp);
      g_clear_error(&error);
    }
}

static void
check_malformed_values(void)
{
  static const gchar* lists[] = { "1,2]", "[1,2", "[1,x]", "[1]2]", "[5000000000]", "[1,2\\]", NULL };
  static const gchar* pairs[] = { "1,2)", "(1,2", "(1,x)", "(1)", "(1,2,3)", "(1,2\\)", NULL };
  const gchar** testp;

  for (testp = lists; *testp; testp++)
    {
      GError* error = NULL;

      check (gconf_value_new_list_from_string(GCONF_VALUE_INT, *testp, &error) == NULL && error != NULL,
             "list `%s' should have been rejected", *testp);
      g_clear_error(&error);
      check (gconf_value_new_list_from_string(GCONF_VALUE_INT, *testp, NULL) == NULL,
             "list `%s' should have been rejected without an error pointer", *testp);
    }

  for (testp = pairs; *testp; testp++)
    {
      GError* error = NULL;

      check (gconf_value_new_pair_from_string(GCONF_VALUE_INT, GCONF_VALUE_INT, *testp, &error) == NULL && error != NULL,
             "pair `%s' should have been rejected", *testp);
      g_clear_error(&error);
      check (gconf_value_new_pair_from_string(GCONF_VALUE_INT, GCONF_VALUE_INT, *testp, NULL) == NULL,
             "pair `%s' should have been rejected without an error pointer", *testp);
    }
}

static void
check_boxed_change_set(void)
{
  GConfChangeSet* cs = gconf_change_set_new();
  GConfChangeSet* copy = g_boxed_copy(gconf_change_set_get_type(), cs);

  check (copy == cs, "a boxed copy of a change set should be the same change set");
  g_boxed_free(gconf_change_set_get_type(), copy);
  gconf_change_set_unref(cs);
}

int 
main (int argc, char** argv)
{
  printf("\nChecking string quoting:");
  
  check_quoting();

  printf("\nChecking malformed lists and pairs:");

  check_malformed_values();

  printf("\nChecking boxed change sets:");

  check_boxed_change_set();

  printf("\n\n");
  
  return 0;
}
