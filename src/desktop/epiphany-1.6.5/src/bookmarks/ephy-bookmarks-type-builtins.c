
/* Generated data (by glib-mkenums) */

#include "ephy-bookmarks-type-builtins.h"



/* enumerations from "ephy-bookmarks.h" */
#include "ephy-bookmarks.h"
static const GEnumValue _ephy_bookmark_property_values[] = {
  { EPHY_NODE_BMK_PROP_TITLE, "EPHY_NODE_BMK_PROP_TITLE", "bmk-prop-title" },
  { EPHY_NODE_BMK_PROP_LOCATION, "EPHY_NODE_BMK_PROP_LOCATION", "bmk-prop-location" },
  { EPHY_NODE_BMK_PROP_KEYWORDS, "EPHY_NODE_BMK_PROP_KEYWORDS", "bmk-prop-keywords" },
  { EPHY_NODE_KEYWORD_PROP_NAME, "EPHY_NODE_KEYWORD_PROP_NAME", "keyword-prop-name" },
  { EPHY_NODE_BMK_PROP_ICON, "EPHY_NODE_BMK_PROP_ICON", "bmk-prop-icon" },
  { EPHY_NODE_KEYWORD_PROP_PRIORITY, "EPHY_NODE_KEYWORD_PROP_PRIORITY", "keyword-prop-priority" },
  { 0, NULL, NULL }
};

GType
ephy_bookmark_property_get_type (void)
{
  static GType type = 0;

  if (G_UNLIKELY (type == 0))
    type = g_enum_register_static ("EphyBookmarkProperty", _ephy_bookmark_property_values);

  return type;
}



/* Generated data ends here */

