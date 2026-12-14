
/* Generated data (by glib-mkenums) */

#include <glib-object.h>
#include "vino-enums.h"



/* enumerations from "../server/vino-server.h" */
#include "../server/vino-server.h"

static const GFlagsValue _vino_auth_method_values[] = {
  { VINO_AUTH_INVALID, "VINO_AUTH_INVALID", "invalid" },
  { VINO_AUTH_NONE, "VINO_AUTH_NONE", "none" },
  { VINO_AUTH_VNC, "VINO_AUTH_VNC", "vnc" },
  { 0, NULL, NULL }
};

GType
vino_auth_method_get_type (void)
{
  static GType type = 0;

  if (!type)
    type = g_flags_register_static ("VinoAuthMethod", _vino_auth_method_values);

  return type;
}



/* enumerations from "../server/vino-prompt.h" */
#include "../server/vino-prompt.h"

static const GEnumValue _vino_prompt_response_values[] = {
  { VINO_RESPONSE_INVALID, "VINO_RESPONSE_INVALID", "invalid" },
  { VINO_RESPONSE_ACCEPT, "VINO_RESPONSE_ACCEPT", "accept" },
  { VINO_RESPONSE_REJECT, "VINO_RESPONSE_REJECT", "reject" },
  { 0, NULL, NULL }
};

GType
vino_prompt_response_get_type (void)
{
  static GType type = 0;

  if (!type)
    type = g_enum_register_static ("VinoPromptResponse", _vino_prompt_response_values);

  return type;
}



/* Generated data ends here */

