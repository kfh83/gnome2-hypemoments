#include <config.h>

#include "json-read.h"

static JsonNode *
member (JsonObject *object, const char *name)
{
	return object ? json_object_get_member (object, name) : NULL;
}

JsonObject *
json_read_object (JsonObject *object, const char *name)
{
	JsonNode *node = member (object, name);

	return node && JSON_NODE_HOLDS_OBJECT (node) ? json_node_get_object (node) : NULL;
}

JsonArray *
json_read_array (JsonObject *object, const char *name)
{
	JsonNode *node = member (object, name);

	return node && JSON_NODE_HOLDS_ARRAY (node) ? json_node_get_array (node) : NULL;
}

const char *
json_read_string (JsonObject *object, const char *name)
{
	JsonNode *node = member (object, name);

	return node && json_node_get_value_type (node) == G_TYPE_STRING ? json_node_get_string (node) : NULL;
}

gboolean
json_read_number (JsonObject *object, const char *name, double *number)
{
	JsonNode *node = member (object, name);
	GType type;

	if (!node || !JSON_NODE_HOLDS_VALUE (node))
		return FALSE;

	type = json_node_get_value_type (node);
	if (type != G_TYPE_DOUBLE && type != G_TYPE_INT64)
		return FALSE;

	*number = json_node_get_double (node);
	return TRUE;
}

JsonObject *
json_read_element (JsonArray *array, guint index)
{
	JsonNode *node;

	if (!array || index >= json_array_get_length (array))
		return NULL;

	node = json_array_get_element (array, index);
	return JSON_NODE_HOLDS_OBJECT (node) ? json_node_get_object (node) : NULL;
}
