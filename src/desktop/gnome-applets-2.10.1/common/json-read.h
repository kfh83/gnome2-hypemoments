#ifndef JSON_READ_H
#define JSON_READ_H

#include <json-glib/json-glib.h>

G_BEGIN_DECLS

/* Each of these reads a member of an object and returns NULL or FALSE when the object is NULL, lacks the member or
 * holds it with another type. The tree that holds the object keeps the result alive.
 */
JsonObject *json_read_object (JsonObject *object, const char *name);
JsonArray *json_read_array (JsonObject *object, const char *name);
const char *json_read_string (JsonObject *object, const char *name);
gboolean json_read_number (JsonObject *object, const char *name, double *number);

/* Returns the object at the index of an array, or NULL. */
JsonObject *json_read_element (JsonArray *array, guint index);

G_END_DECLS

#endif
