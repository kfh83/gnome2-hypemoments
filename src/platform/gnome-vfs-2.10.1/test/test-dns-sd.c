/* Looks up services for check_dns_sd.py.
 * usage: test-dns-sd browse|browse-events <domain> <type>
 *        test-dns-sd resolve|resolve-wait|cancel <domain> <type> <name> <milliseconds> */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <libgnomevfs/gnome-vfs-init.h>
#include <libgnomevfs/gnome-vfs-dns-sd.h>

static GMainLoop *loop;

static void
print_service (const char *event, const GnomeVFSDNSSDService *service)
{
	printf ("%s\t%s\t%s\t%s\n", event, service->name, service->type, service->domain);
	fflush (stdout);
}

static void
print_text (gpointer key, gpointer value, gpointer data)
{
	printf ("\t%s=%s", (char *) key, value != NULL ? (char *) value : "(none)");
}

static void
print_host (GnomeVFSResult result, const char *host, int port, const GHashTable *text)
{
	if (result == GNOME_VFS_OK) {
		printf ("%s\t%d", host, port);
		g_hash_table_foreach ((GHashTable *) text, print_text, NULL);
		printf ("\n");
	} else {
		printf ("%s\n", gnome_vfs_result_to_string (result));
	}
	fflush (stdout);
}

static void
browse_event (GnomeVFSDNSSDBrowseHandle *handle, GnomeVFSDNSSDServiceStatus status,
	      const GnomeVFSDNSSDService *service, gpointer data)
{
	print_service (status == GNOME_VFS_DNS_SD_SERVICE_ADDED ? "added" : "removed", service);
}

static void
resolved (GnomeVFSDNSSDResolveHandle *handle, GnomeVFSResult result, const GnomeVFSDNSSDService *service,
	  const char *host, int port, const GHashTable *text, int text_raw_len, const char *text_raw, gpointer data)
{
	print_host (result, host, port, text);
}

static void
quit (gpointer data)
{
	g_main_loop_quit (loop);
}

/* The browse ends, and its destroy function ends the program. */
static gboolean
stdin_closed (GIOChannel *channel, GIOCondition condition, gpointer browse)
{
	gnome_vfs_dns_sd_stop_browse (browse);
	return FALSE;
}

int
main (int argc, char **argv)
{
	const char *command = argv[1], *domain = argv[2], *type = argv[3];
	GnomeVFSDNSSDBrowseHandle *browse;
	GnomeVFSDNSSDResolveHandle *resolve;
	GnomeVFSDNSSDService *services;
	GnomeVFSResult result;
	GHashTable *text = NULL;
	GIOChannel *channel;
	char *host = NULL;
	int n_services, port = 0, i;

	if (!gnome_vfs_init ())
		return 2;
	loop = g_main_loop_new (NULL, FALSE);

	if (strcmp (command, "browse") == 0) {
		result = gnome_vfs_dns_sd_browse_sync (domain, type, 3000, &n_services, &services);
		if (result != GNOME_VFS_OK)
			printf ("%s\n", gnome_vfs_result_to_string (result));
		for (i = 0; i < n_services; i++)
			print_service ("service", &services[i]);
		gnome_vfs_dns_sd_service_list_free (services, n_services);
	} else if (strcmp (command, "browse-events") == 0) {
		gnome_vfs_dns_sd_browse (&browse, domain, type, browse_event, NULL, quit);
		channel = g_io_channel_unix_new (0);
		g_io_add_watch (channel, G_IO_HUP, stdin_closed, browse);
		g_io_channel_unref (channel);
		g_main_loop_run (loop);
	} else if (strcmp (command, "resolve") == 0) {
		result = gnome_vfs_dns_sd_resolve_sync (argv[4], type, domain, atoi (argv[5]),
							&host, &port, &text, NULL, NULL);
		print_host (result, host, port, text);
		if (result == GNOME_VFS_OK) {
			g_hash_table_destroy (text);
			g_free (host);
		}
	} else {
		gnome_vfs_dns_sd_resolve (&resolve, argv[4], type, domain, atoi (argv[5]), resolved, NULL, quit);
		if (strcmp (command, "cancel") == 0)
			gnome_vfs_dns_sd_cancel_resolve (resolve);
		g_main_loop_run (loop);
	}

	g_main_loop_unref (loop);
	gnome_vfs_shutdown ();
	return 0;
}
