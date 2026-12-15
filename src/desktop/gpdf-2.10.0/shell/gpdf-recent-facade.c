#include <aconf.h>
#include <string.h>
#include "gpdf-recent-facade.h"

#define RECENT_GROUP "gpdf"

struct _GPdfRecentFacadePrivate {
	GtkRecentManager *recent_manager;
};

G_DEFINE_TYPE_WITH_PRIVATE (GPdfRecentFacade, gpdf_recent_facade, G_TYPE_OBJECT)

static void
impl_add_uri (GPdfRecentFacade *facade, const char *uri)
{
	static gchar *groups[] = { RECENT_GROUP, NULL };
	GtkRecentData data;

	if (uri == NULL || *uri == '\0')
		return;

	memset (&data, 0, sizeof (data));
	data.mime_type = "application/pdf";
	data.app_name = "gpdf";
	data.app_exec = "gpdf %u";
	data.groups = groups;

	gtk_recent_manager_add_full (facade->priv->recent_manager, uri, &data);
}

void
gpdf_recent_facade_add_uri (GPdfRecentFacade *facade, const char *uri)
{
	GPDF_RECENT_FACADE_GET_CLASS (facade)->add_uri (facade, uri);
}

static GtkRecentManager *
impl_get_manager (GPdfRecentFacade *facade)
{
	return facade->priv->recent_manager;
}

GtkRecentManager *
gpdf_recent_facade_get_manager (GPdfRecentFacade *facade)
{
	return GPDF_RECENT_FACADE_GET_CLASS (facade)->get_manager (facade);
}

GtkRecentFilter *
gpdf_recent_facade_create_filter (void)
{
	GtkRecentFilter *filter;

	filter = gtk_recent_filter_new ();
	gtk_recent_filter_add_mime_type (filter, "application/pdf");
	gtk_recent_filter_add_group (filter, RECENT_GROUP);
	return filter;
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
gpdf_recent_facade_get_items (GPdfRecentFacade *facade)
{
	GtkRecentManager *manager;
	GList *all_items, *l, *filtered = NULL;
	gint count = 0;

	manager = gpdf_recent_facade_get_manager (facade);
	if (manager == NULL)
		return NULL;

	all_items = gtk_recent_manager_get_items (manager);
	all_items = g_list_sort (all_items, compare_recent_mru);

	for (l = all_items; l != NULL; l = l->next) {
		GtkRecentInfo *info = (GtkRecentInfo *) l->data;
		const gchar *mime = gtk_recent_info_get_mime_type (info);
		gboolean match = FALSE;

		if (mime != NULL && strcmp (mime, "application/pdf") == 0)
			match = TRUE;
		else if (gtk_recent_info_has_group (info, RECENT_GROUP))
			match = TRUE;

		if (match && count < GPDF_MAX_RECENTS) {
			filtered = g_list_append (filtered, gtk_recent_info_ref (info));
			count++;
		}
		gtk_recent_info_unref (info);
	}
	g_list_free (all_items);

	return filtered;
}

static void
gpdf_recent_facade_init (GPdfRecentFacade *facade)
{
	facade->priv = gpdf_recent_facade_get_instance_private (facade);
	facade->priv->recent_manager = gtk_recent_manager_get_default ();
}

static void
gpdf_recent_facade_class_init (GPdfRecentFacadeClass *klass)
{
	klass->add_uri = impl_add_uri;
	klass->get_manager = impl_get_manager;
}
