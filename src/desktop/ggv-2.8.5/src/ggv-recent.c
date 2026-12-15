#ifdef HAVE_CONFIG_H
#include <config.h>
#endif

#include <string.h>
#include "ggv-recent.h"

static GtkRecentManager *recent_manager = NULL;

GtkRecentManager *
ggv_recent_get_manager (void)
{
	if (recent_manager == NULL)
		recent_manager = gtk_recent_manager_get_default ();
	return recent_manager;
}

GtkRecentFilter *
ggv_recent_create_filter (void)
{
	GtkRecentFilter *filter;

	filter = gtk_recent_filter_new ();
	gtk_recent_filter_add_mime_type (filter, "application/postscript");
	gtk_recent_filter_add_mime_type (filter, "application/x-gzpostscript");
	gtk_recent_filter_add_group (filter, "ggv");
	return filter;
}

void
ggv_recent_init (void)
{
	recent_manager = gtk_recent_manager_get_default ();
}

void
ggv_recent_add_uri (const gchar *uri)
{
	static gchar *groups[] = { "ggv", NULL };
	GtkRecentData data;

	if (uri == NULL || *uri == '\0')
		return;

	memset (&data, 0, sizeof (data));
	data.mime_type = "application/postscript";
	data.app_name = "ggv";
	data.app_exec = "ggv %u";
	data.groups = groups;

	gtk_recent_manager_add_full (ggv_recent_get_manager (), uri, &data);
}

static gint
compare_recent_mru (gconstpointer a, gconstpointer b)
{
	time_t ta = gtk_recent_info_get_modified ((GtkRecentInfo *) a);
	time_t tb = gtk_recent_info_get_modified ((GtkRecentInfo *) b);

	if (tb > ta)
		return 1;
	if (tb < ta)
		return -1;
	return 0;
}

GList *
ggv_recent_get_items (void)
{
	GList *all_items, *l, *filtered = NULL;
	gint count = 0;

	all_items = gtk_recent_manager_get_items (ggv_recent_get_manager ());
	all_items = g_list_sort (all_items, compare_recent_mru);

	for (l = all_items; l != NULL; l = l->next) {
		GtkRecentInfo *info = (GtkRecentInfo *) l->data;
		const gchar *mime = gtk_recent_info_get_mime_type (info);
		gboolean match = FALSE;

		if (mime != NULL &&
		    (strcmp (mime, "application/postscript") == 0 ||
		     strcmp (mime, "application/x-gzpostscript") == 0))
			match = TRUE;
		else if (gtk_recent_info_has_group (info, "ggv"))
			match = TRUE;

		if (match && count < GGV_RECENT_MAX_ENTRIES) {
			filtered = g_list_append (filtered, gtk_recent_info_ref (info));
			count++;
		}
		gtk_recent_info_unref (info);
	}
	g_list_free (all_items);

	return filtered;
}
