#include <config.h>
#include <dlfcn.h>
#include <string.h>
#include <glib.h>
#include <gtk/gtk.h>
#include <glade/glade.h>

#include <libedataserver/e-dbhash.h>
#include <libedataserver/e-sexp.h>
#include <libedataserver/e-util.h>
#include <libedataserver/e-source.h>
#include <libedataserver/e-source-group.h>
#include <libedataserver/e-account.h>

#include <camel/camel.h>
#include <camel/camel-mime-message.h>
#include <camel/camel-internet-address.h>
#include <camel/camel-stream-mem.h>

#include <libebook/e-contact.h>
#include <libebook/e-book-query.h>

#include <libecal/e-cal-component.h>
#include <libical/ical.h>

static void
test_libedataserver (const char *tmp_dir)
{
	char *db_path;
	EDbHash *hash;
	ESExp *sexp;
	ESExpResult *res;
	const char *found;
	EAccount *acc;

	/* Test Berkeley DB wrapper against system libdb */
	db_path = g_build_filename (tmp_dir, "test.db", NULL);
	hash = e_dbhash_new (db_path);
	g_assert (hash != NULL);
	e_dbhash_add (hash, "key1", "hello world");
	g_assert (e_dbhash_compare (hash, "key1", "hello world") == E_DBHASH_STATUS_SAME);
	g_assert (e_dbhash_compare (hash, "key1", "changed") == E_DBHASH_STATUS_DIFFERENT);
	e_dbhash_remove (hash, "key1");
	g_assert (e_dbhash_compare (hash, "key1", "hello world") == E_DBHASH_STATUS_NOT_FOUND);
	e_dbhash_write (hash);
	e_dbhash_destroy (hash);
	g_free (db_path);

	/* Test e_util_utf8_strstrcase (including decomposition table) */
	found = e_util_utf8_strstrcase ("Hello Evolution World", "evolution");
	g_assert (found != NULL && strncmp (found, "Evolution", 9) == 0);

	/* Test ESExp evaluation */
	sexp = e_sexp_new ();
	e_sexp_input_text (sexp, "(and #t (not #f))", 17);
	g_assert (e_sexp_parse (sexp) == 0);
	res = e_sexp_eval (sexp);
	g_assert (res != NULL && res->type == ESEXP_RES_BOOL && res->value.bool == TRUE);
	e_sexp_result_free (sexp, res);
	e_sexp_unref (sexp);

	/* Test EAccount XML serialization round-trip */
	acc = e_account_new ();
	acc->name = g_strdup ("Test Account");
	acc->id->address = g_strdup ("user@example.com");
	{
		char *xml = e_account_to_xml (acc);
		EAccount *acc2 = e_account_new_from_xml (xml);
		g_assert (acc2 != NULL);
		g_assert (acc2->id->address != NULL &&
			  strcmp (acc2->id->address, "user@example.com") == 0);
		g_object_unref (acc2);
		g_free (xml);
	}
	g_object_unref (acc);
}

static void
test_camel (const char *tmp_dir)
{
	CamelMimeMessage *msg;
	CamelInternetAddress *addr;
	CamelStream *stream;
	GByteArray *buf;
	const char *name = NULL, *email = NULL;

	g_assert (camel_init (tmp_dir, FALSE) == 0);

	addr = camel_internet_address_new ();
	g_assert (camel_address_decode (CAMEL_ADDRESS (addr), "Alice Example <alice@example.org>") == 1);
	g_assert (camel_internet_address_get (addr, 0, &name, &email));
	g_assert (strcmp (name, "Alice Example") == 0);
	g_assert (strcmp (email, "alice@example.org") == 0);

	msg = camel_mime_message_new ();
	camel_mime_message_set_subject (msg, "GNOME 2.10 Test");
	camel_mime_message_set_from (msg, addr);
	camel_mime_part_set_content (CAMEL_MIME_PART (msg), "Hello from GNOME 2.10\n", 22, "text/plain");

	buf = g_byte_array_new ();
	stream = camel_stream_mem_new_with_byte_array (buf);
	g_assert (camel_data_wrapper_write_to_stream (CAMEL_DATA_WRAPPER (msg), stream) > 0);
	g_assert (buf->len > 0);
	g_assert (g_strstr_len ((const char *) buf->data, buf->len, "GNOME 2.10 Test") != NULL);

	camel_object_unref (stream);
	camel_object_unref (msg);
	camel_object_unref (addr);
}

static void
test_ebook (void)
{
	const char *vcard_str =
		"BEGIN:VCARD\r\n"
		"VERSION:3.0\r\n"
		"FN:Ada Lovelace\r\n"
		"N:Lovelace;Ada;;;\r\n"
		"EMAIL;TYPE=INTERNET:ada@example.org\r\n"
		"END:VCARD\r\n";
	EContact *contact;
	EBookQuery *q;
	char *qstr;

	contact = e_contact_new_from_vcard (vcard_str);
	g_assert (contact != NULL);
	g_assert (strcmp (e_contact_get_const (contact, E_CONTACT_FULL_NAME), "Ada Lovelace") == 0);
	g_assert (strcmp (e_contact_get_const (contact, E_CONTACT_EMAIL_1), "ada@example.org") == 0);
	g_object_unref (contact);

	q = e_book_query_field_test (E_CONTACT_FULL_NAME, E_BOOK_QUERY_CONTAINS, "Ada");
	qstr = e_book_query_to_string (q);
	g_assert (qstr != NULL && strstr (qstr, "Ada") != NULL);
	g_free (qstr);
	e_book_query_unref (q);
}

static void
test_ecal_and_libical (void)
{
	const char *ics =
		"BEGIN:VEVENT\r\n"
		"UID:eds-port-test-1\r\n"
		"SUMMARY:GNOME 2.10 Release\r\n"
		"DTSTART:20050309T120000Z\r\n"
		"DTEND:20050309T130000Z\r\n"
		"END:VEVENT\r\n";
	ECalComponent *comp;
	ECalComponentText summary;
	const char *uid = NULL;
	icalcomponent *ic;

	comp = e_cal_component_new_from_string (ics);
	g_assert (comp != NULL);
	e_cal_component_get_uid (comp, &uid);
	g_assert (uid != NULL && strcmp (uid, "eds-port-test-1") == 0);
	e_cal_component_get_summary (comp, &summary);
	g_assert (summary.value != NULL && strcmp (summary.value, "GNOME 2.10 Release") == 0);
	g_object_unref (comp);

	ic = icalcomponent_new_from_string ((char *) ics);
	g_assert (ic != NULL);
	g_assert (icalcomponent_isa (ic) == ICAL_VEVENT_COMPONENT);
	icalcomponent_free (ic);
}

static void
test_glade_and_server (const char *src_root, const char *server_file)
{
	const char *glades[2] = {
		"e-categories-dialog.glade",
		"e-name-selector-dialog.glade",
	};
	char *contents = NULL;
	gsize len = 0;
	GError *err = NULL;
	size_t i;

	for (i = 0; i < 2; i++) {
		char *path = g_build_filename (src_root, "libedataserverui", glades[i], NULL);
		GladeXML *xml = glade_xml_new (path, NULL, NULL);
		g_assert (xml != NULL);
		g_object_unref (xml);
		g_free (path);
	}

	g_assert (g_file_get_contents (server_file, &contents, &len, &err));
	g_assert (err == NULL);
	g_assert (strstr (contents, "OAFIID:GNOME_Evolution_DataServer_BookFactory:1.2") != NULL);
	g_assert (strstr (contents, "OAFIID:GNOME_Evolution_DataServer_CalFactory:1.2") != NULL);
	g_free (contents);
}

static void
test_modules_dlopen (int argc, char **argv, int start_idx)
{
	int i;
	for (i = start_idx; i < argc; i++) {
		void *h = dlopen (argv[i], RTLD_NOW | RTLD_LOCAL);
		if (h == NULL) {
			g_error ("dlopen(%s) failed: %s", argv[i], dlerror ());
		}
		dlclose (h);
	}
}

int
main (int argc, char *argv[])
{
	const char *tmp_dir;

	g_assert (argc >= 3);
	tmp_dir = g_getenv ("TEST_FOLDER");
	g_assert (tmp_dir != NULL);

	gtk_init (&argc, &argv);

	test_libedataserver (tmp_dir);
	test_camel (tmp_dir);
	test_ebook ();
	test_ecal_and_libical ();
	test_glade_and_server (argv[1], argv[2]);
	test_modules_dlopen (argc, argv, 3);

	return 0;
}
