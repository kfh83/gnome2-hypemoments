#include <aconf.h>
#include "gpdf-recent-view-toolitem.h"
#include "gpdf-recent-facade.h"

#include <glib/gi18n.h>

struct _GPdfRecentViewToolitemPrivate {
	GtkTooltips *tooltips;
	GtkWidget *menu;
};

G_DEFINE_TYPE_WITH_PRIVATE (GPdfRecentViewToolitem, gpdf_recent_view_toolitem,
                            GTK_TYPE_MENU_TOOL_BUTTON)

enum {
	ITEM_ACTIVATE_SIGNAL,
	LAST_SIGNAL
};

static guint gpdf_recent_view_toolitem_signals [LAST_SIGNAL];

static void
activate_cb (GtkRecentChooser *chooser, gpointer user_data)
{
	gchar *uri;

	g_return_if_fail (GPDF_IS_RECENT_VIEW_TOOLITEM (user_data));

	uri = gtk_recent_chooser_get_current_uri (chooser);
	if (uri != NULL) {
		g_signal_emit (
			G_OBJECT (user_data),
			gpdf_recent_view_toolitem_signals [ITEM_ACTIVATE_SIGNAL],
			0, uri);
		g_free (uri);
	}
}

void
gpdf_recent_view_toolitem_set_manager (GPdfRecentViewToolitem *toolitem,
                                       GtkRecentManager       *manager)
{
	GPdfRecentViewToolitemPrivate *priv;

	g_return_if_fail (GPDF_IS_RECENT_VIEW_TOOLITEM (toolitem));

	priv = toolitem->priv;
	if (priv->menu != NULL) {
		g_object_unref (priv->menu);
		priv->menu = NULL;
	}

	if (manager != NULL)
		priv->menu = gtk_recent_chooser_menu_new_for_manager (manager);
	else
		priv->menu = gtk_recent_chooser_menu_new ();

	g_object_ref_sink (priv->menu);
	gtk_recent_chooser_add_filter (GTK_RECENT_CHOOSER (priv->menu),
				       gpdf_recent_facade_create_filter ());
	gtk_recent_chooser_set_limit (GTK_RECENT_CHOOSER (priv->menu),
				      GPDF_MAX_RECENTS);
	gtk_recent_chooser_set_sort_type (GTK_RECENT_CHOOSER (priv->menu),
					  GTK_RECENT_SORT_MRU);
	gtk_recent_chooser_set_show_icons (GTK_RECENT_CHOOSER (priv->menu), TRUE);
	gtk_recent_chooser_set_show_numbers (GTK_RECENT_CHOOSER (priv->menu), FALSE);
	g_signal_connect_object (G_OBJECT (priv->menu), "item-activated",
				 G_CALLBACK (activate_cb), toolitem, 0);
	gtk_widget_show (priv->menu);

	gtk_menu_tool_button_set_menu (GTK_MENU_TOOL_BUTTON (toolitem),
				       priv->menu);
}

static void
gpdf_recent_view_toolitem_dispose (GObject *object)
{
	GPdfRecentViewToolitem *toolitem = GPDF_RECENT_VIEW_TOOLITEM (object);

	if (toolitem->priv->tooltips) {
		g_object_unref (toolitem->priv->tooltips);
		toolitem->priv->tooltips = NULL;
	}

	if (toolitem->priv->menu) {
		g_object_unref (toolitem->priv->menu);
		toolitem->priv->menu = NULL;
	}

	G_OBJECT_CLASS (gpdf_recent_view_toolitem_parent_class)->dispose (object);
}

static void
gpdf_recent_view_toolitem_init (GPdfRecentViewToolitem *toolitem)
{
	GPdfRecentViewToolitemPrivate *priv;
	AtkObject *atk_obj;

	GTK_WIDGET_UNSET_FLAGS (toolitem, GTK_CAN_FOCUS);

	toolitem->priv = priv = gpdf_recent_view_toolitem_get_instance_private (toolitem);

	priv->tooltips = gtk_tooltips_new ();
	g_object_ref_sink (priv->tooltips);
	gtk_tool_item_set_tooltip (GTK_TOOL_ITEM (toolitem), priv->tooltips,
				   _("Open a file"), NULL);
	gtk_menu_tool_button_set_arrow_tooltip (
		GTK_MENU_TOOL_BUTTON (toolitem), priv->tooltips,
		_("Open a recently used file"), NULL);

	atk_obj = gtk_widget_get_accessible (GTK_WIDGET (toolitem));
	atk_object_set_name (atk_obj, _("Recent"));

	priv->menu = NULL;
}

static void
gpdf_recent_view_toolitem_class_init (GPdfRecentViewToolitemClass *klass)
{
	G_OBJECT_CLASS (klass)->dispose = gpdf_recent_view_toolitem_dispose;

	gpdf_recent_view_toolitem_signals [ITEM_ACTIVATE_SIGNAL] = g_signal_new (
		"item_activate",
		G_TYPE_FROM_CLASS (klass),
		G_SIGNAL_RUN_LAST,
		G_STRUCT_OFFSET (GPdfRecentViewToolitemClass, item_activate),
		NULL, NULL,
		g_cclosure_marshal_VOID__STRING,
		G_TYPE_NONE, 1,
		G_TYPE_STRING);

	klass->item_activate = NULL;
}
