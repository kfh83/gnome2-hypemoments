/*
 * Native GTK 2 Polkit Authentication Agent for GNOME 2.10.
 *
 * Registers with polkitd for the current logind/elogind session and presents
 * a native GTK 2 dialog whenever an action (UDisks2 mount, cpufreq-selector,
 * pkexec, etc.) requires interactive authorization.
 */

#include <config.h>

#define POLKIT_AGENT_I_KNOW_API_IS_SUBJECT_TO_CHANGE

#include <glib/gi18n.h>
#include <glib-unix.h>
#include <gtk/gtk.h>
#include <polkitagent/polkitagent.h>
#include <pwd.h>
#include <signal.h>
#include <string.h>
#include <unistd.h>

typedef struct {
	PolkitAgentListener parent_instance;
} GsmPolkitListener;

typedef struct {
	PolkitAgentListenerClass parent_class;
} GsmPolkitListenerClass;

static GType gsm_polkit_listener_get_type (void);
G_DEFINE_TYPE (GsmPolkitListener, gsm_polkit_listener, POLKIT_AGENT_TYPE_LISTENER)

typedef struct {
	GTask              *task;
	GCancellable       *cancellable;
	gulong              cancel_id;
	guint               cancel_idle_id;
	char               *cookie;
	GList              *identities;
	PolkitIdentity     *selected_identity;
	PolkitAgentSession *session;

	GtkWidget          *dialog;
	GtkWidget          *identity_combo;
	GtkWidget          *prompt_label;
	GtkWidget          *entry;
	GtkWidget          *info_label;
	GtkWidget          *auth_button;

	gboolean            cancelled;
	gboolean            switching_identity;
	gboolean            has_error;
	gboolean            finished;
} AuthRequest;

static char *
format_identity_label (PolkitIdentity *identity)
{
	if (POLKIT_IS_UNIX_USER (identity)) {
		uid_t uid = (uid_t) polkit_unix_user_get_uid (POLKIT_UNIX_USER (identity));
		struct passwd *pw = getpwuid (uid);
		if (pw != NULL) {
			if (pw->pw_gecos != NULL && pw->pw_gecos[0] != '\0') {
				char *comma = strchr (pw->pw_gecos, ',');
				char *gecos = comma ? g_strndup (pw->pw_gecos, (gsize) (comma - pw->pw_gecos))
				                    : g_strdup (pw->pw_gecos);
				if (gecos[0] != '\0' && strcmp (gecos, pw->pw_name) != 0) {
					char *label = g_strdup_printf ("%s (%s)", gecos, pw->pw_name);
					g_free (gecos);
					return label;
				}
				g_free (gecos);
			}
			return g_strdup (pw->pw_name);
		}
	}
	return polkit_identity_to_string (identity);
}

static void auth_request_start_session (AuthRequest *req);

static void
auth_request_clear_session (AuthRequest *req)
{
	if (req->session != NULL) {
		g_signal_handlers_disconnect_by_data (req->session, req);
		g_object_unref (req->session);
		req->session = NULL;
	}
}

static void
auth_request_finish (AuthRequest *req, gboolean gained_auth, gboolean cancelled)
{
	if (req->finished)
		return;
	req->finished = TRUE;

	if (req->cancellable != NULL && req->cancel_id != 0) {
		g_cancellable_disconnect (req->cancellable, req->cancel_id);
		req->cancel_id = 0;
	}
	if (req->cancel_idle_id != 0) {
		g_source_remove (req->cancel_idle_id);
		req->cancel_idle_id = 0;
	}

	auth_request_clear_session (req);

	if (req->dialog != NULL) {
		GtkWidget *dlg = req->dialog;
		req->dialog = NULL;
		g_signal_handlers_disconnect_by_data (dlg, req);
		gtk_widget_destroy (dlg);
	}

	if (cancelled) {
		g_task_return_new_error (req->task,
		                         POLKIT_ERROR,
		                         POLKIT_ERROR_CANCELLED,
		                         "Authentication dialog was dismissed by the user");
	} else {
		g_task_return_boolean (req->task, gained_auth);
	}

	g_object_unref (req->task);
	g_clear_object (&req->cancellable);
	g_free (req->cookie);
	g_list_free_full (req->identities, g_object_unref);
	g_free (req);
}

static void
on_session_request (PolkitAgentSession *session,
                    const char         *request,
                    gboolean            echo_on,
                    gpointer            user_data)
{
	AuthRequest *req = user_data;
	const char *label_text = (request != NULL && request[0] != '\0') ? request : _("Password:");

	gtk_label_set_text (GTK_LABEL (req->prompt_label), label_text);
	gtk_entry_set_text (GTK_ENTRY (req->entry), "");
	gtk_entry_set_visibility (GTK_ENTRY (req->entry), echo_on);
	gtk_widget_set_sensitive (req->entry, TRUE);
	gtk_widget_set_sensitive (req->auth_button, TRUE);
	if (req->identity_combo != NULL)
		gtk_widget_set_sensitive (req->identity_combo, TRUE);

	gtk_widget_show_all (req->dialog);
	if (gtk_label_get_text (GTK_LABEL (req->info_label))[0] == '\0')
		gtk_widget_hide (req->info_label);
	gtk_window_present (GTK_WINDOW (req->dialog));
	gtk_widget_grab_focus (req->entry);
}

static void
on_session_show_info (PolkitAgentSession *session,
                      const char         *text,
                      gpointer            user_data)
{
	AuthRequest *req = user_data;
	char *escaped = g_markup_escape_text (text ? text : "", -1);

	gtk_label_set_markup (GTK_LABEL (req->info_label), escaped);
	gtk_widget_show (req->info_label);
	g_free (escaped);
}

static void
on_session_show_error (PolkitAgentSession *session,
                       const char         *text,
                       gpointer            user_data)
{
	AuthRequest *req = user_data;
	char *markup = g_markup_printf_escaped ("<span foreground=\"#cc0000\">%s</span>",
	                                        text ? text : _("Authentication failed."));

	gtk_label_set_markup (GTK_LABEL (req->info_label), markup);
	gtk_widget_show (req->info_label);
	req->has_error = TRUE;
	g_free (markup);
}

static void
on_session_completed (PolkitAgentSession *session,
                      gboolean            gained_authorization,
                      gpointer            user_data)
{
	AuthRequest *req = user_data;

	auth_request_clear_session (req);

	if (req->switching_identity) {
		req->switching_identity = FALSE;
		auth_request_start_session (req);
		return;
	}

	if (gained_authorization) {
		auth_request_finish (req, TRUE, FALSE);
		return;
	}

	if (req->cancelled) {
		auth_request_finish (req, FALSE, TRUE);
		return;
	}

	/* Wrong password: let the user try again. */
	if (!req->has_error)
		on_session_show_error (NULL, _("Authentication failed. Please try again."), req);
	auth_request_start_session (req);
}

static void
auth_request_start_session (AuthRequest *req)
{
	auth_request_clear_session (req);

	if (req->selected_identity == NULL) {
		auth_request_finish (req, FALSE, FALSE);
		return;
	}

	gtk_widget_set_sensitive (req->entry, FALSE);
	gtk_widget_set_sensitive (req->auth_button, FALSE);

	req->session = polkit_agent_session_new (req->selected_identity, req->cookie);
	g_signal_connect (req->session, "request", G_CALLBACK (on_session_request), req);
	g_signal_connect (req->session, "show-info", G_CALLBACK (on_session_show_info), req);
	g_signal_connect (req->session, "show-error", G_CALLBACK (on_session_show_error), req);
	g_signal_connect (req->session, "completed", G_CALLBACK (on_session_completed), req);

	polkit_agent_session_initiate (req->session);
}

static void
on_identity_changed (GtkComboBox *combo, gpointer user_data)
{
	AuthRequest *req = user_data;
	int idx = gtk_combo_box_get_active (combo);
	PolkitIdentity *chosen;

	if (idx < 0)
		return;

	chosen = g_list_nth_data (req->identities, (guint) idx);
	if (chosen == NULL || chosen == req->selected_identity)
		return;

	req->selected_identity = chosen;
	gtk_label_set_text (GTK_LABEL (req->info_label), "");
	gtk_widget_hide (req->info_label);

	if (req->session != NULL) {
		req->switching_identity = TRUE;
		polkit_agent_session_cancel (req->session);
	} else {
		auth_request_start_session (req);
	}
}

static void
on_dialog_response (GtkDialog *dialog, int response_id, gpointer user_data)
{
	AuthRequest *req = user_data;

	if (response_id == GTK_RESPONSE_OK) {
		const char *password = gtk_entry_get_text (GTK_ENTRY (req->entry));

		req->has_error = FALSE;
		gtk_widget_set_sensitive (req->entry, FALSE);
		gtk_widget_set_sensitive (req->auth_button, FALSE);
		if (req->identity_combo != NULL)
			gtk_widget_set_sensitive (req->identity_combo, FALSE);

		if (req->session != NULL)
			polkit_agent_session_response (req->session, password);
	} else {
		if (req->cancelled)
			return;
		req->cancelled = TRUE;
		if (req->session != NULL)
			polkit_agent_session_cancel (req->session);
		else
			auth_request_finish (req, FALSE, TRUE);
	}
}

static gboolean
on_cancellable_idle (gpointer user_data)
{
	AuthRequest *req = user_data;

	req->cancel_idle_id = 0;
	if (!req->finished && !req->cancelled) {
		req->cancelled = TRUE;
		if (req->session != NULL)
			polkit_agent_session_cancel (req->session);
		else
			auth_request_finish (req, FALSE, TRUE);
	}
	return FALSE;
}

static void
on_cancellable_cancelled (GCancellable *cancellable, gpointer user_data)
{
	AuthRequest *req = user_data;

	if (req->cancel_idle_id == 0)
		req->cancel_idle_id = g_idle_add (on_cancellable_idle, req);
}

static void
build_auth_dialog (AuthRequest *req, const char *message, const char *action_id)
{
	GtkWidget *hbox;
	GtkWidget *image;
	GtkWidget *vbox;
	GtkWidget *msg_label;
	GtkWidget *table;
	GtkWidget *user_label;
	char *markup;
	guint n_identities;
	uid_t self_uid = getuid ();
	int default_idx = 0;
	int i = 0;
	GList *l;

	req->dialog = gtk_dialog_new_with_buttons (
		_("Authenticate"),
		NULL,
		0,
		GTK_STOCK_CANCEL, GTK_RESPONSE_CANCEL,
		NULL);
	req->auth_button = gtk_dialog_add_button (GTK_DIALOG (req->dialog),
	                                          _("_Authenticate"),
	                                          GTK_RESPONSE_OK);
	gtk_dialog_set_default_response (GTK_DIALOG (req->dialog), GTK_RESPONSE_OK);
	gtk_dialog_set_has_separator (GTK_DIALOG (req->dialog), FALSE);
	gtk_window_set_resizable (GTK_WINDOW (req->dialog), FALSE);
	gtk_window_set_position (GTK_WINDOW (req->dialog), GTK_WIN_POS_CENTER);
	gtk_window_set_keep_above (GTK_WINDOW (req->dialog), TRUE);
	gtk_window_set_icon_name (GTK_WINDOW (req->dialog), "dialog-password");
	gtk_container_set_border_width (GTK_CONTAINER (req->dialog), 6);

	hbox = gtk_hbox_new (FALSE, 12);
	gtk_container_set_border_width (GTK_CONTAINER (hbox), 6);
	gtk_box_pack_start (GTK_BOX (GTK_DIALOG (req->dialog)->vbox), hbox, TRUE, TRUE, 0);

	image = gtk_image_new_from_stock (GTK_STOCK_DIALOG_AUTHENTICATION, GTK_ICON_SIZE_DIALOG);
	gtk_misc_set_alignment (GTK_MISC (image), 0.5, 0.0);
	gtk_box_pack_start (GTK_BOX (hbox), image, FALSE, FALSE, 0);

	vbox = gtk_vbox_new (FALSE, 8);
	gtk_box_pack_start (GTK_BOX (hbox), vbox, TRUE, TRUE, 0);

	msg_label = gtk_label_new (NULL);
	markup = g_markup_printf_escaped (
		"<big><b>%s</b></big>",
		(message != NULL && message[0] != '\0') ? message : _("Authentication is required"));
	gtk_label_set_markup (GTK_LABEL (msg_label), markup);
	g_free (markup);
	gtk_label_set_line_wrap (GTK_LABEL (msg_label), TRUE);
	gtk_misc_set_alignment (GTK_MISC (msg_label), 0.0, 0.5);
	gtk_box_pack_start (GTK_BOX (vbox), msg_label, FALSE, FALSE, 0);

	if (action_id != NULL && action_id[0] != '\0') {
		GtkWidget *sub = gtk_label_new (
			_("An application is attempting to perform an action that requires privileges. "
			  "Authentication is required to perform this action."));
		gtk_label_set_line_wrap (GTK_LABEL (sub), TRUE);
		gtk_misc_set_alignment (GTK_MISC (sub), 0.0, 0.5);
		gtk_box_pack_start (GTK_BOX (vbox), sub, FALSE, FALSE, 0);
	}

	table = gtk_table_new (2, 2, FALSE);
	gtk_table_set_row_spacings (GTK_TABLE (table), 6);
	gtk_table_set_col_spacings (GTK_TABLE (table), 12);
	gtk_box_pack_start (GTK_BOX (vbox), table, FALSE, FALSE, 4);

	user_label = gtk_label_new (_("User:"));
	gtk_misc_set_alignment (GTK_MISC (user_label), 0.0, 0.5);
	gtk_table_attach (GTK_TABLE (table), user_label, 0, 1, 0, 1, GTK_FILL, 0, 0, 0);

	n_identities = g_list_length (req->identities);
	for (l = req->identities, i = 0; l != NULL; l = l->next, i++) {
		PolkitIdentity *id = POLKIT_IDENTITY (l->data);
		if (POLKIT_IS_UNIX_USER (id) &&
		    (uid_t) polkit_unix_user_get_uid (POLKIT_UNIX_USER (id)) == self_uid) {
			default_idx = i;
			break;
		}
	}
	req->selected_identity = g_list_nth_data (req->identities, (guint) default_idx);

	if (n_identities > 1) {
		req->identity_combo = gtk_combo_box_new_text ();
		for (l = req->identities; l != NULL; l = l->next) {
			char *name = format_identity_label (POLKIT_IDENTITY (l->data));
			gtk_combo_box_append_text (GTK_COMBO_BOX (req->identity_combo), name);
			g_free (name);
		}
		gtk_combo_box_set_active (GTK_COMBO_BOX (req->identity_combo), default_idx);
		g_signal_connect (req->identity_combo, "changed",
		                  G_CALLBACK (on_identity_changed), req);
		gtk_table_attach (GTK_TABLE (table), req->identity_combo,
		                  1, 2, 0, 1, GTK_EXPAND | GTK_FILL, 0, 0, 0);
	} else {
		char *name = req->selected_identity ? format_identity_label (req->selected_identity)
		                                    : g_strdup ("");
		GtkWidget *val = gtk_label_new (name);
		g_free (name);
		gtk_misc_set_alignment (GTK_MISC (val), 0.0, 0.5);
		gtk_table_attach (GTK_TABLE (table), val,
		                  1, 2, 0, 1, GTK_EXPAND | GTK_FILL, 0, 0, 0);
	}

	req->prompt_label = gtk_label_new (_("Password:"));
	gtk_misc_set_alignment (GTK_MISC (req->prompt_label), 0.0, 0.5);
	gtk_table_attach (GTK_TABLE (table), req->prompt_label, 0, 1, 1, 2, GTK_FILL, 0, 0, 0);

	req->entry = gtk_entry_new ();
	gtk_entry_set_visibility (GTK_ENTRY (req->entry), FALSE);
	gtk_entry_set_activates_default (GTK_ENTRY (req->entry), TRUE);
	gtk_entry_set_width_chars (GTK_ENTRY (req->entry), 28);
	gtk_table_attach (GTK_TABLE (table), req->entry,
	                  1, 2, 1, 2, GTK_EXPAND | GTK_FILL, 0, 0, 0);

	req->info_label = gtk_label_new ("");
	gtk_label_set_line_wrap (GTK_LABEL (req->info_label), TRUE);
	gtk_misc_set_alignment (GTK_MISC (req->info_label), 0.0, 0.5);
	gtk_box_pack_start (GTK_BOX (vbox), req->info_label, FALSE, FALSE, 0);

	g_signal_connect (req->dialog, "response", G_CALLBACK (on_dialog_response), req);
}

static gpointer
copy_object_ref (gconstpointer src, gpointer user_data)
{
	return g_object_ref ((gpointer) src);
}

static void
gsm_polkit_listener_initiate_authentication (PolkitAgentListener *listener,
                                             const char          *action_id,
                                             const char          *message,
                                             const char          *icon_name,
                                             PolkitDetails       *details,
                                             const char          *cookie,
                                             GList               *identities,
                                             GCancellable        *cancellable,
                                             GAsyncReadyCallback  callback,
                                             gpointer             user_data)
{
	AuthRequest *req;

	req = g_new0 (AuthRequest, 1);
	req->task = g_task_new (listener, cancellable, callback, user_data);
	req->cookie = g_strdup (cookie);
	req->identities = g_list_copy_deep (identities, copy_object_ref, NULL);

	if (cancellable != NULL) {
		req->cancellable = g_object_ref (cancellable);
		req->cancel_id = g_cancellable_connect (cancellable,
		                                        G_CALLBACK (on_cancellable_cancelled),
		                                        req,
		                                        NULL);
	}

	build_auth_dialog (req, message, action_id);
	auth_request_start_session (req);
}

static gboolean
gsm_polkit_listener_initiate_authentication_finish (PolkitAgentListener  *listener,
                                                    GAsyncResult         *res,
                                                    GError              **error)
{
	return g_task_propagate_boolean (G_TASK (res), error);
}

static void
gsm_polkit_listener_init (GsmPolkitListener *listener)
{
}

static void
gsm_polkit_listener_class_init (GsmPolkitListenerClass *klass)
{
	PolkitAgentListenerClass *listener_class = POLKIT_AGENT_LISTENER_CLASS (klass);

	listener_class->initiate_authentication = gsm_polkit_listener_initiate_authentication;
	listener_class->initiate_authentication_finish = gsm_polkit_listener_initiate_authentication_finish;
}

static gboolean
on_sigterm (gpointer user_data)
{
	gtk_main_quit ();
	return G_SOURCE_REMOVE;
}

int
main (int argc, char **argv)
{
	PolkitAgentListener *listener;
	PolkitSubject *subject;
	GError *error = NULL;
	gpointer handle;

	bindtextdomain (GETTEXT_PACKAGE, GNOMELOCALEDIR);
	bind_textdomain_codeset (GETTEXT_PACKAGE, "UTF-8");
	textdomain (GETTEXT_PACKAGE);

	gtk_init (&argc, &argv);

	subject = polkit_unix_session_new_for_process_sync (getpid (), NULL, &error);
	if (subject == NULL) {
		g_clear_error (&error);
		subject = polkit_unix_process_new_for_owner (getpid (), 0, getuid ());
	}

	listener = g_object_new (gsm_polkit_listener_get_type (), NULL);
	handle = polkit_agent_listener_register (listener,
	                                         POLKIT_AGENT_REGISTER_FLAGS_NONE,
	                                         subject,
	                                         "/org/gnome/PolicyKit1/AuthenticationAgent",
	                                         NULL,
	                                         &error);
	g_object_unref (subject);

	if (handle == NULL) {
		g_printerr ("gnome-polkit-agent: failed to register polkit agent: %s\n",
		            error ? error->message : "unknown error");
		g_clear_error (&error);
		g_object_unref (listener);
		return 1;
	}

	g_unix_signal_add (SIGTERM, on_sigterm, NULL);
	g_unix_signal_add (SIGINT, on_sigterm, NULL);

	gtk_main ();

	polkit_agent_listener_unregister (handle);
	g_object_unref (listener);
	return 0;
}
