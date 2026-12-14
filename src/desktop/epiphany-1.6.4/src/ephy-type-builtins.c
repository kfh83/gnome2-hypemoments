
/* Generated data (by glib-mkenums) */

#include "ephy-type-builtins.h"



/* enumerations from "ephy-link.h" */
#include "ephy-link.h"
static const GFlagsValue _ephy_link_flags_values[] = {
  { EPHY_LINK_NEW_WINDOW, "EPHY_LINK_NEW_WINDOW", "new-window" },
  { EPHY_LINK_NEW_TAB, "EPHY_LINK_NEW_TAB", "new-tab" },
  { EPHY_LINK_JUMP_TO, "EPHY_LINK_JUMP_TO", "jump-to" },
  { 0, NULL, NULL }
};

GType
ephy_link_flags_get_type (void)
{
  static GType type = 0;

  if (G_UNLIKELY (type == 0))
    type = g_flags_register_static ("EphyLinkFlags", _ephy_link_flags_values);

  return type;
}



/* enumerations from "ephy-shell.h" */
#include "ephy-shell.h"
static const GEnumValue _ephy_shell_error_values[] = {
  { EPHY_SHELL_ERROR_MISSING_SERVER, "EPHY_SHELL_ERROR_MISSING_SERVER", "missing-server" },
  { EPHY_SHELL_ERROR_OBJECT_REG_FAILED, "EPHY_SHELL_ERROR_OBJECT_REG_FAILED", "object-reg-failed" },
  { EPHY_SHELL_ERROR_FACTORY_REG_FAILED, "EPHY_SHELL_ERROR_FACTORY_REG_FAILED", "factory-reg-failed" },
  { 0, NULL, NULL }
};

GType
ephy_shell_error_get_type (void)
{
  static GType type = 0;

  if (G_UNLIKELY (type == 0))
    type = g_enum_register_static ("EphyShellError", _ephy_shell_error_values);

  return type;
}


static const GFlagsValue _ephy_shell_startup_flags_values[] = {
  { EPHY_SHELL_STARTUP_TABS, "EPHY_SHELL_STARTUP_TABS", "tabs" },
  { EPHY_SHELL_STARTUP_EXISTING_WINDOW, "EPHY_SHELL_STARTUP_EXISTING_WINDOW", "existing-window" },
  { EPHY_SHELL_STARTUP_FULLSCREEN, "EPHY_SHELL_STARTUP_FULLSCREEN", "fullscreen" },
  { EPHY_SHELL_STARTUP_BOOKMARKS_EDITOR, "EPHY_SHELL_STARTUP_BOOKMARKS_EDITOR", "bookmarks-editor" },
  { EPHY_SHELL_STARTUP_SESSION, "EPHY_SHELL_STARTUP_SESSION", "session" },
  { EPHY_SHELL_STARTUP_IMPORT_BOOKMARKS, "EPHY_SHELL_STARTUP_IMPORT_BOOKMARKS", "import-bookmarks" },
  { EPHY_SHELL_STARTUP_ADD_BOOKMARK, "EPHY_SHELL_STARTUP_ADD_BOOKMARK", "add-bookmark" },
  { 0, NULL, NULL }
};

GType
ephy_shell_startup_flags_get_type (void)
{
  static GType type = 0;

  if (G_UNLIKELY (type == 0))
    type = g_flags_register_static ("EphyShellStartupFlags", _ephy_shell_startup_flags_values);

  return type;
}


static const GFlagsValue _ephy_new_tab_flags_values[] = {
  { EPHY_NEW_TAB_HOME_PAGE, "EPHY_NEW_TAB_HOME_PAGE", "home-page" },
  { EPHY_NEW_TAB_NEW_PAGE, "EPHY_NEW_TAB_NEW_PAGE", "new-page" },
  { EPHY_NEW_TAB_OPEN_PAGE, "EPHY_NEW_TAB_OPEN_PAGE", "open-page" },
  { EPHY_NEW_TAB_FULLSCREEN_MODE, "EPHY_NEW_TAB_FULLSCREEN_MODE", "fullscreen-mode" },
  { EPHY_NEW_TAB_DONT_SHOW_WINDOW, "EPHY_NEW_TAB_DONT_SHOW_WINDOW", "dont-show-window" },
  { EPHY_NEW_TAB_APPEND_LAST, "EPHY_NEW_TAB_APPEND_LAST", "append-last" },
  { EPHY_NEW_TAB_APPEND_AFTER, "EPHY_NEW_TAB_APPEND_AFTER", "append-after" },
  { EPHY_NEW_TAB_JUMP, "EPHY_NEW_TAB_JUMP", "jump" },
  { EPHY_NEW_TAB_IN_NEW_WINDOW, "EPHY_NEW_TAB_IN_NEW_WINDOW", "in-new-window" },
  { EPHY_NEW_TAB_IN_EXISTING_WINDOW, "EPHY_NEW_TAB_IN_EXISTING_WINDOW", "in-existing-window" },
  { 0, NULL, NULL }
};

GType
ephy_new_tab_flags_get_type (void)
{
  static GType type = 0;

  if (G_UNLIKELY (type == 0))
    type = g_flags_register_static ("EphyNewTabFlags", _ephy_new_tab_flags_values);

  return type;
}



/* enumerations from "ephy-tab.h" */
#include "ephy-tab.h"
static const GFlagsValue _ephy_tab_navigation_flags_values[] = {
  { EPHY_TAB_NAV_UP, "EPHY_TAB_NAV_UP", "up" },
  { EPHY_TAB_NAV_BACK, "EPHY_TAB_NAV_BACK", "back" },
  { EPHY_TAB_NAV_FORWARD, "EPHY_TAB_NAV_FORWARD", "forward" },
  { 0, NULL, NULL }
};

GType
ephy_tab_navigation_flags_get_type (void)
{
  static GType type = 0;

  if (G_UNLIKELY (type == 0))
    type = g_flags_register_static ("EphyTabNavigationFlags", _ephy_tab_navigation_flags_values);

  return type;
}


static const GEnumValue _ephy_tab_address_expire_values[] = {
  { EPHY_TAB_ADDRESS_EXPIRE_NOW, "EPHY_TAB_ADDRESS_EXPIRE_NOW", "now" },
  { EPHY_TAB_ADDRESS_EXPIRE_NEXT, "EPHY_TAB_ADDRESS_EXPIRE_NEXT", "next" },
  { EPHY_TAB_ADDRESS_EXPIRE_CURRENT, "EPHY_TAB_ADDRESS_EXPIRE_CURRENT", "current" },
  { 0, NULL, NULL }
};

GType
ephy_tab_address_expire_get_type (void)
{
  static GType type = 0;

  if (G_UNLIKELY (type == 0))
    type = g_enum_register_static ("EphyTabAddressExpire", _ephy_tab_address_expire_values);

  return type;
}



/* enumerations from "ephy-navigation-action.h" */
#include "ephy-navigation-action.h"
static const GEnumValue _ephy_navigation_direction_values[] = {
  { EPHY_NAVIGATION_DIRECTION_UP, "EPHY_NAVIGATION_DIRECTION_UP", "up" },
  { EPHY_NAVIGATION_DIRECTION_BACK, "EPHY_NAVIGATION_DIRECTION_BACK", "back" },
  { EPHY_NAVIGATION_DIRECTION_FORWARD, "EPHY_NAVIGATION_DIRECTION_FORWARD", "forward" },
  { 0, NULL, NULL }
};

GType
ephy_navigation_direction_get_type (void)
{
  static GType type = 0;

  if (G_UNLIKELY (type == 0))
    type = g_enum_register_static ("EphyNavigationDirection", _ephy_navigation_direction_values);

  return type;
}



/* Generated data ends here */

