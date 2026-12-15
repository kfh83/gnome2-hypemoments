#include <aconf.h>
#include "gpdf-recent-facade.h"

G_DEFINE_TYPE (MockRecentFacade, mock_recent_facade, GPDF_TYPE_RECENT_FACADE)

static void
impl_add_uri (GPdfRecentFacade *facade, const char *uri)
{
	g_object_set_data_full (G_OBJECT (facade), "added_uri",
				g_strdup (uri), g_free);
}

static void
mock_recent_facade_init (MockRecentFacade *facade)
{
}

static void
mock_recent_facade_class_init (MockRecentFacadeClass *klass)
{
	GPDF_RECENT_FACADE_CLASS (klass)->add_uri = impl_add_uri;
}
