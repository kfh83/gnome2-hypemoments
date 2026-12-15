#include <libgnome/gnome-macros.h>

#include "eog-info-view-detail.h"


GNOME_CLASS_BOILERPLATE (EogInfoViewDetail,
			 eog_info_view_detail,
			 GtkTreeView,
			 GTK_TYPE_TREE_VIEW);


static void
eog_info_view_detail_finalize (GObject *object)
{

	GNOME_CALL_PARENT (G_OBJECT_CLASS, finalize, (object));
}

static void
eog_info_view_detail_dispose (GObject *object)
{
	GNOME_CALL_PARENT (G_OBJECT_CLASS, dispose, (object));
}

static void
eog_info_view_detail_instance_init (EogInfoViewDetail *obj)
{
}

static void 
eog_info_view_detail_class_init (EogInfoViewDetailClass *klass)
{
	GObjectClass *object_class = (GObjectClass*) klass;

	object_class->finalize = eog_info_view_detail_finalize;
	object_class->dispose = eog_info_view_detail_dispose;
}


