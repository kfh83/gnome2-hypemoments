/* -*- Mode: C; tab-width: 8; indent-tabs-mode: t; c-basic-offset: 8 -*- */

#include <math.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include <glib/gstdio.h>

#include <libsoup/soup.h>
#include <libsoup/soup-address.h>
#include <libsoup/soup-headers.h>
#include <libsoup/soup-server.h>
#include <libsoup/soup-server-auth.h>
#include <libsoup/soup-server-message.h>
#include <libsoup/soup-session-async.h>
#include <libsoup/soup-session-sync.h>
#include <libsoup/soup-soap-message.h>
#include <libsoup/soup-soap-response.h>
#include <libsoup/soup-xmlrpc-message.h>
#include <libsoup/soup-xmlrpc-response.h>

static void
echo_handler (SoupServerContext *ctx, SoupMessage *msg, gpointer user_data)
{
	if (ctx->method_id == SOUP_METHOD_ID_GET) {
		const char *reply = "hello from loopback";
		soup_message_set_response (msg, "text/plain",
					   SOUP_BUFFER_STATIC,
					   (char *) reply, strlen (reply));
		soup_message_set_status (msg, SOUP_STATUS_OK);
	} else if (ctx->method_id == SOUP_METHOD_ID_POST) {
		soup_message_set_response (msg, "application/octet-stream",
					   SOUP_BUFFER_SYSTEM_OWNED,
					   g_memdup2 (msg->request.body, msg->request.length),
					   msg->request.length);
		soup_message_set_status (msg, SOUP_STATUS_OK);
	} else {
		soup_message_set_status (msg, SOUP_STATUS_METHOD_NOT_ALLOWED);
	}
	soup_server_message_set_encoding (SOUP_SERVER_MESSAGE (msg),
					  SOUP_TRANSFER_CONTENT_LENGTH);
}

static gboolean
auth_check_cb (SoupServerAuthContext *auth_ctx, SoupServerAuth *auth,
	       SoupMessage *msg, gpointer data)
{
	const char *user;

	if (!auth)
		return FALSE;

	user = soup_server_auth_get_user (auth);
	if (!user || strcmp (user, "alice") != 0)
		return FALSE;

	return soup_server_auth_check_passwd (auth, "secret");
}

static void
auth_handler (SoupServerContext *ctx, SoupMessage *msg, gpointer user_data)
{
	const char *reply = "authorized";
	soup_message_set_response (msg, "text/plain",
				   SOUP_BUFFER_STATIC,
				   (char *) reply, strlen (reply));
	soup_message_set_status (msg, SOUP_STATUS_OK);
	soup_server_message_set_encoding (SOUP_SERVER_MESSAGE (msg),
					  SOUP_TRANSFER_CONTENT_LENGTH);
}

typedef struct {
	const char *username;
	const char *password;
	int attempts;
} AuthCreds;

static void
client_auth_cb (SoupSession *session, SoupMessage *msg,
		const char *auth_type, const char *auth_realm,
		char **username, char **password, gpointer user_data)
{
	AuthCreds *creds = user_data;

	if (creds->attempts++ > 0)
		return;

	*username = g_strdup (creds->username);
	*password = g_strdup (creds->password);
}

static void
async_done_cb (SoupMessage *msg, gpointer user_data)
{
	GMainLoop *loop = user_data;
	g_main_loop_quit (loop);
}

static SoupMessage *
run_async_message (SoupSession *session, SoupMessage *msg)
{
	GMainLoop *loop = g_main_loop_new (NULL, FALSE);

	g_object_ref (msg);
	soup_session_queue_message (session, msg, async_done_cb, loop);
	g_main_loop_run (loop);
	g_main_loop_unref (loop);
	return msg;
}

typedef struct {
	char *url;
	guint status;
	char *body;
	GMainLoop *loop;
} SyncReq;

static gboolean
quit_idle_cb (gpointer data)
{
	g_main_loop_quit (data);
	return FALSE;
}

static gpointer
sync_client_thread (gpointer data)
{
	SyncReq *req = data;
	SoupSession *session;
	SoupMessage *msg;

	session = soup_session_sync_new ();
	msg = soup_message_new ("GET", req->url);
	req->status = soup_session_send_message (session, msg);
	req->body = g_strndup (msg->response.body, msg->response.length);
	g_object_unref (msg);
	g_object_unref (session);

	g_idle_add (quit_idle_cb, req->loop);
	return NULL;
}

static void
test_http_and_auth (void)
{
	SoupAddress *addr;
	SoupServer *server;
	SoupServerAuthContext basic_ctx, digest_ctx;
	SoupSession *session;
	SoupMessage *msg;
	guint port;
	char *url;
	const char *payload = "post body payload 12345";
	AuthCreds creds;

	addr = soup_address_new ("127.0.0.1", SOUP_ADDRESS_ANY_PORT);
	g_assert (soup_address_resolve_sync (addr) == SOUP_STATUS_OK);

	server = soup_server_new (SOUP_SERVER_INTERFACE, addr,
				  SOUP_SERVER_PORT, SOUP_ADDRESS_ANY_PORT,
				  NULL);
	g_object_unref (addr);
	g_assert (server != NULL);
	port = soup_server_get_port (server);
	g_assert (port > 0);

	soup_server_add_handler (server, "/echo", NULL, echo_handler, NULL, NULL);

	memset (&basic_ctx, 0, sizeof (basic_ctx));
	basic_ctx.types = SOUP_AUTH_TYPE_BASIC;
	basic_ctx.callback = auth_check_cb;
	basic_ctx.basic_info.realm = "BasicRealm";
	soup_server_add_handler (server, "/basic", &basic_ctx, auth_handler, NULL, NULL);

	memset (&digest_ctx, 0, sizeof (digest_ctx));
	digest_ctx.types = SOUP_AUTH_TYPE_DIGEST;
	digest_ctx.callback = auth_check_cb;
	digest_ctx.digest_info.realm = "DigestRealm";
	digest_ctx.digest_info.allow_algorithms = SOUP_ALGORITHM_MD5;
	soup_server_add_handler (server, "/digest", &digest_ctx, auth_handler, NULL, NULL);

	soup_server_run_async (server);

	/* Async GET */
	session = soup_session_async_new ();
	url = g_strdup_printf ("http://127.0.0.1:%u/echo", port);
	msg = soup_message_new ("GET", url);
	run_async_message (session, msg);
	g_assert (msg->status_code == SOUP_STATUS_OK);
	g_assert (msg->response.length == strlen ("hello from loopback"));
	g_assert (memcmp (msg->response.body, "hello from loopback", msg->response.length) == 0);
	g_object_unref (msg);

	/* Async POST echo */
	msg = soup_message_new ("POST", url);
	soup_message_set_request (msg, "application/octet-stream",
				  SOUP_BUFFER_STATIC,
				  (char *) payload, strlen (payload));
	run_async_message (session, msg);
	g_assert (msg->status_code == SOUP_STATUS_OK);
	g_assert (msg->response.length == strlen (payload));
	g_assert (memcmp (msg->response.body, payload, msg->response.length) == 0);
	g_object_unref (msg);

	/* Sync GET from worker thread */
	{
		SyncReq req;
		GThread *thread;

		req.url = url;
		req.status = 0;
		req.body = NULL;
		req.loop = g_main_loop_new (NULL, FALSE);

		thread = g_thread_new ("sync-client", sync_client_thread, &req);
		g_main_loop_run (req.loop);
		g_thread_join (thread);
		g_main_loop_unref (req.loop);

		g_assert (req.status == SOUP_STATUS_OK);
		g_assert (strcmp (req.body, "hello from loopback") == 0);
		g_free (req.body);
	}
	g_free (url);

	/* Basic auth: wrong password fails, right password succeeds */
	url = g_strdup_printf ("http://127.0.0.1:%u/basic", port);
	creds.username = "alice";
	creds.password = "wrong";
	creds.attempts = 0;
	g_signal_connect (session, "authenticate", G_CALLBACK (client_auth_cb), &creds);
	msg = soup_message_new ("GET", url);
	run_async_message (session, msg);
	g_assert (msg->status_code == SOUP_STATUS_UNAUTHORIZED);
	g_object_unref (msg);
	g_object_unref (session);

	session = soup_session_async_new ();
	creds.username = "alice";
	creds.password = "secret";
	creds.attempts = 0;
	g_signal_connect (session, "authenticate", G_CALLBACK (client_auth_cb), &creds);
	msg = soup_message_new ("GET", url);
	run_async_message (session, msg);
	g_assert (msg->status_code == SOUP_STATUS_OK);
	g_assert (msg->response.length == strlen ("authorized"));
	g_assert (memcmp (msg->response.body, "authorized", msg->response.length) == 0);
	g_object_unref (msg);
	g_free (url);
	g_object_unref (session);

	/* Digest auth round-trip */
	session = soup_session_async_new ();
	url = g_strdup_printf ("http://127.0.0.1:%u/digest", port);
	creds.username = "alice";
	creds.password = "secret";
	creds.attempts = 0;
	g_signal_connect (session, "authenticate", G_CALLBACK (client_auth_cb), &creds);
	msg = soup_message_new ("GET", url);
	run_async_message (session, msg);
	g_assert (msg->status_code == SOUP_STATUS_OK);
	g_assert (msg->response.length == strlen ("authorized"));
	g_assert (memcmp (msg->response.body, "authorized", msg->response.length) == 0);
	g_object_unref (msg);
	g_free (url);
	g_object_unref (session);

	soup_server_quit (server);
	g_object_unref (server);
}

static void
generate_cert (const char *cert_path, const char *key_path, const char *cn)
{
	char *subj = g_strdup_printf ("/CN=%s", cn);
	char *san = g_strdup_printf ("subjectAltName=IP:127.0.0.1,DNS:%s", cn);
	char *argv[] = {
		"openssl", "req", "-x509",
		"-newkey", "rsa:2048",
		"-nodes",
		"-keyout", (char *) key_path,
		"-out", (char *) cert_path,
		"-days", "1",
		"-subj", subj,
		"-addext", san,
		NULL
	};
	int exit_status = 0;
	GError *error = NULL;
	gboolean ok;

	ok = g_spawn_sync (NULL, argv, NULL,
			   G_SPAWN_SEARCH_PATH | G_SPAWN_STDOUT_TO_DEV_NULL | G_SPAWN_STDERR_TO_DEV_NULL,
			   NULL, NULL, NULL, NULL, &exit_status, &error);
	if (error) {
		g_printerr ("openssl spawn failed: %s\n", error->message);
		g_error_free (error);
	}
	g_free (subj);
	g_free (san);
	g_assert (ok && exit_status == 0);
}

static void
test_https_gnutls (void)
{
	char *tmpdir;
	char *cert_path, *key_path, *other_cert, *other_key;
	SoupAddress *addr;
	SoupServer *server;
	SoupSession *session;
	SoupMessage *msg;
	guint port;
	char *url;
	const char *payload = "tls encrypted payload";

	tmpdir = g_dir_make_tmp ("libsoup-tls-XXXXXX", NULL);
	g_assert (tmpdir != NULL);
	cert_path = g_build_filename (tmpdir, "cert.pem", NULL);
	key_path = g_build_filename (tmpdir, "key.pem", NULL);
	other_cert = g_build_filename (tmpdir, "other-cert.pem", NULL);
	other_key = g_build_filename (tmpdir, "other-key.pem", NULL);

	generate_cert (cert_path, key_path, "localhost");
	generate_cert (other_cert, other_key, "other.example");

	addr = soup_address_new ("127.0.0.1", SOUP_ADDRESS_ANY_PORT);
	g_assert (soup_address_resolve_sync (addr) == SOUP_STATUS_OK);

	server = soup_server_new (SOUP_SERVER_INTERFACE, addr,
				  SOUP_SERVER_PORT, SOUP_ADDRESS_ANY_PORT,
				  SOUP_SERVER_SSL_CERT_FILE, cert_path,
				  SOUP_SERVER_SSL_KEY_FILE, key_path,
				  NULL);
	g_object_unref (addr);
	g_assert (server != NULL);
	g_assert (soup_server_get_protocol (server) == SOUP_PROTOCOL_HTTPS);
	port = soup_server_get_port (server);

	soup_server_add_handler (server, "/echo", NULL, echo_handler, NULL, NULL);
	soup_server_run_async (server);

	url = g_strdup_printf ("https://127.0.0.1:%u/echo", port);

	/* 1. HTTPS without CA file (unverified client) */
	session = soup_session_async_new ();
	msg = soup_message_new ("POST", url);
	soup_message_set_request (msg, "application/octet-stream",
				  SOUP_BUFFER_STATIC,
				  (char *) payload, strlen (payload));
	run_async_message (session, msg);
	g_assert (msg->status_code == SOUP_STATUS_OK);
	g_assert (msg->response.length == strlen (payload));
	g_assert (memcmp (msg->response.body, payload, msg->response.length) == 0);
	g_object_unref (msg);
	g_object_unref (session);

	/* 2. HTTPS with matching CA file (verified cert + IP SAN) */
	session = soup_session_async_new_with_options (SOUP_SESSION_SSL_CA_FILE, cert_path, NULL);
	msg = soup_message_new ("GET", url);
	run_async_message (session, msg);
	g_assert (msg->status_code == SOUP_STATUS_OK);
	g_assert (msg->response.length == strlen ("hello from loopback"));
	g_assert (memcmp (msg->response.body, "hello from loopback", msg->response.length) == 0);
	g_object_unref (msg);
	g_object_unref (session);

	/* 3. HTTPS with mismatched CA file must reject the peer certificate */
	session = soup_session_async_new_with_options (SOUP_SESSION_SSL_CA_FILE, other_cert, NULL);
	msg = soup_message_new ("GET", url);
	run_async_message (session, msg);
	g_assert (!SOUP_STATUS_IS_SUCCESSFUL (msg->status_code));
	g_object_unref (msg);
	g_object_unref (session);

	g_free (url);
	soup_server_quit (server);
	g_object_unref (server);

	g_unlink (cert_path);
	g_unlink (key_path);
	g_unlink (other_cert);
	g_unlink (other_key);
	g_rmdir (tmpdir);
	g_free (cert_path);
	g_free (key_path);
	g_free (other_cert);
	g_free (other_key);
	g_free (tmpdir);
}

static void
test_xmlrpc_and_soap (void)
{
	SoupXmlrpcResponse *resp;
	SoupXmlrpcValue *val;
	SoupXmlrpcMessage *xmsg;
	SoupSoapMessage *smsg;
	SoupSoapResponse *sresp;
	xmlChar *xml;
	long ival = 0;
	double dval = 0.0;
	gboolean bval = FALSE;
	char *sval = NULL;

	/* XML-RPC int */
	resp = soup_xmlrpc_response_new_from_string (
		"<?xml version=\"1.0\"?><methodResponse><params><param><value><int>42</int></value></param></params></methodResponse>");
	g_assert (resp != NULL);
	val = soup_xmlrpc_response_get_value (resp);
	g_assert (val != NULL);
	g_assert (soup_xmlrpc_value_get_int (val, &ival));
	g_assert (ival == 42);
	g_object_unref (resp);

	/* XML-RPC invalid int must fail cleanly */
	resp = soup_xmlrpc_response_new_from_string (
		"<?xml version=\"1.0\"?><methodResponse><params><param><value><int>42abc</int></value></param></params></methodResponse>");
	g_assert (resp != NULL);
	val = soup_xmlrpc_response_get_value (resp);
	g_assert (!soup_xmlrpc_value_get_int (val, &ival));
	g_object_unref (resp);

	/* XML-RPC double */
	resp = soup_xmlrpc_response_new_from_string (
		"<?xml version=\"1.0\"?><methodResponse><params><param><value><double>3.5</double></value></param></params></methodResponse>");
	g_assert (resp != NULL);
	val = soup_xmlrpc_response_get_value (resp);
	g_assert (soup_xmlrpc_value_get_double (val, &dval));
	g_assert (fabs (dval - 3.5) < 1e-9);
	g_object_unref (resp);

	/* XML-RPC boolean true and false */
	resp = soup_xmlrpc_response_new_from_string (
		"<?xml version=\"1.0\"?><methodResponse><params><param><value><boolean>1</boolean></value></param></params></methodResponse>");
	g_assert (resp != NULL);
	val = soup_xmlrpc_response_get_value (resp);
	bval = FALSE;
	g_assert (soup_xmlrpc_value_get_boolean (val, &bval));
	g_assert (bval == TRUE);
	g_object_unref (resp);

	resp = soup_xmlrpc_response_new_from_string (
		"<?xml version=\"1.0\"?><methodResponse><params><param><value><boolean>0</boolean></value></param></params></methodResponse>");
	g_assert (resp != NULL);
	val = soup_xmlrpc_response_get_value (resp);
	bval = TRUE;
	g_assert (soup_xmlrpc_value_get_boolean (val, &bval));
	g_assert (bval == FALSE);
	g_object_unref (resp);

	/* XML-RPC string */
	resp = soup_xmlrpc_response_new_from_string (
		"<?xml version=\"1.0\"?><methodResponse><params><param><value><string>hello</string></value></param></params></methodResponse>");
	g_assert (resp != NULL);
	val = soup_xmlrpc_response_get_value (resp);
	g_assert (soup_xmlrpc_value_get_string (val, &sval));
	g_assert (strcmp (sval, "hello") == 0);
	g_free (sval);
	g_object_unref (resp);

	/* XML-RPC message boolean serialization */
	xmsg = soup_xmlrpc_message_new ("http://127.0.0.1/rpc");
	soup_xmlrpc_message_start_call (xmsg, "ping");
	soup_xmlrpc_message_start_param (xmsg);
	soup_xmlrpc_message_write_boolean (xmsg, TRUE);
	soup_xmlrpc_message_end_param (xmsg);
	soup_xmlrpc_message_start_param (xmsg);
	soup_xmlrpc_message_write_boolean (xmsg, FALSE);
	soup_xmlrpc_message_end_param (xmsg);
	soup_xmlrpc_message_end_call (xmsg);
	xml = soup_xmlrpc_message_to_string (xmsg);
	g_assert (xml != NULL);
	g_assert (strstr ((const char *) xml, "<boolean>1</boolean>") != NULL);
	g_assert (strstr ((const char *) xml, "<boolean>0</boolean>") != NULL);
	xmlFree (xml);
	g_object_unref (xmsg);

	/* SOAP message persist + response parse */
	smsg = soup_soap_message_new ("POST", "http://127.0.0.1/soap", FALSE, NULL, NULL, NULL);
	soup_soap_message_start_envelope (smsg);
	soup_soap_message_start_body (smsg);
	soup_soap_message_start_element (smsg, "Echo", NULL, NULL);
	soup_soap_message_write_string (smsg, "ok");
	soup_soap_message_end_element (smsg);
	soup_soap_message_end_body (smsg);
	soup_soap_message_end_envelope (smsg);
	soup_soap_message_persist (smsg);
	g_assert (SOUP_MESSAGE (smsg)->request.body != NULL);
	g_assert (strstr (SOUP_MESSAGE (smsg)->request.body, "<Echo>ok</Echo>") != NULL);
	g_object_unref (smsg);

	sresp = soup_soap_response_new_from_string (
		"<?xml version=\"1.0\"?>"
		"<SOAP-ENV:Envelope xmlns:SOAP-ENV=\"http://schemas.xmlsoap.org/soap/envelope/\">"
		"<SOAP-ENV:Body><EchoResponse><Result>ok</Result></EchoResponse></SOAP-ENV:Body>"
		"</SOAP-ENV:Envelope>");
	g_assert (sresp != NULL);
	g_assert (strcmp (soup_soap_response_get_method_name (sresp), "EchoResponse") == 0);
	g_object_unref (sresp);
}

static void
test_headers_boundary (void)
{
	GHashTable *hdrs;
	char *method = NULL, *path = NULL;
	SoupHttpVersion ver = SOUP_HTTP_1_0;
	char *req;

	/* 20-char method exceeds char method[16]; must not overflow the stack */
	req = g_strdup ("ABCDEFGHIJKLMNOPQRST /path HTTP/1.1\r\nHost: localhost\r\n");
	hdrs = g_hash_table_new_full (soup_str_case_hash, soup_str_case_equal,
				      g_free, (GDestroyNotify) g_slist_free);
	g_assert (!soup_headers_parse_request (req, strlen (req), hdrs, &method, &path, &ver));
	g_free (method);
	g_free (path);
	g_hash_table_destroy (hdrs);
	g_free (req);

	/* Valid request still parses cleanly */
	req = g_strdup ("GET /hello HTTP/1.1\r\nHost: localhost\r\n");
	hdrs = g_hash_table_new (soup_str_case_hash, soup_str_case_equal);
	g_assert (soup_headers_parse_request (req, strlen (req), hdrs, &method, &path, &ver));
	g_assert (strcmp (method, "GET") == 0);
	g_assert (strcmp (path, "/hello") == 0);
	g_assert (ver == SOUP_HTTP_1_1);
	g_free (method);
	g_free (path);
	soup_message_clear_headers (hdrs);
	g_hash_table_destroy (hdrs);
	g_free (req);
}

int
main (void)
{
	test_headers_boundary ();
	test_xmlrpc_and_soap ();
	test_http_and_auth ();
	test_https_gnutls ();
	printf ("test-loopback: OK\n");
	return 0;
}
