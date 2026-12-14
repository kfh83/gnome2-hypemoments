/**
 * bonobo-config-bag.c: config bag object implementation.
 *
 * Author:
 *   Dietmar Maurer (dietmar@ximian.com)
 *   Rodrigo Moya   (rodrigo@ximian.com)
 *
 * Copyright 2000 Ximian, Inc.
 */
#include <config.h>
#include <bonobo/Bonobo.h>
#include <bonobo/bonobo-arg.h>
#include <bonobo/bonobo-i18n.h>
#include <bonobo/bonobo-main.h>
#include <bonobo/bonobo-exception.h>
#include <string.h>

#include "bonobo-config-bag.h"

#define PARENT_TYPE (BONOBO_TYPE_OBJECT)

#define GET_BAG_FROM_SERVANT(servant) BONOBO_CONFIG_BAG (bonobo_object (servant))

static GObjectClass *parent_class = NULL;

#define CLASS(o) BONOBO_CONFIG_BAG_CLASS (G_OBJECT_GET_CLASS (o))

/* The GConf folder for a filter.  An empty filter stands for the bag itself. */
static char *
get_dir (BonoboConfigBag *cb, const CORBA_char *filter)
{
	return *filter ? g_strconcat (cb->path, "/", filter, NULL) : g_strdup (cb->path);
}

/* The name of an entry within its folder, which is what the other methods take. */
static const char *
get_name (const GConfEntry *entry)
{
	return strrchr (gconf_entry_get_key (entry), '/') + 1;
}

static void
bonobo_config_bag_finalize (GObject *object)
{
	BonoboConfigBag *cb = BONOBO_CONFIG_BAG (object);

	g_free (cb->path);
	g_object_unref (G_OBJECT (cb->conf_client));

	parent_class->finalize (object);
}

static Bonobo_KeyList *
impl_Bonobo_PropertyBag_getKeys (PortableServer_Servant  servant,
				 const CORBA_char       *filter,
				 CORBA_Environment      *ev)
{
	BonoboConfigBag *cb = GET_BAG_FROM_SERVANT (servant);
	char            *path;
	Bonobo_KeyList  *retval;
	GSList          *slist, *sl;
	GError          *err = NULL;
	int              length;
	int              n;

	if (strchr (filter, '/')) {
		bonobo_exception_set (ev, ex_Bonobo_PropertyBag_NotFound);
		return NULL;
	}

	path = get_dir (cb, filter);

	/* get keys from GConf */
	slist = gconf_client_all_entries (cb->conf_client, path, &err);
	g_free (path);
	if (err) {
		bonobo_exception_general_error_set (ev, NULL, "%s", err->message);
		g_error_free (err);
		return CORBA_OBJECT_NIL;
	}

	/* create CORBA sequence */
	length = g_slist_length (slist);
	retval = Bonobo_KeyList__alloc ();
	retval->_length = length;
	CORBA_sequence_set_release (retval, TRUE);
	retval->_buffer = Bonobo_KeyList_allocbuf (length);

	for (sl = slist, n = 0; n < length; sl = sl->next, n++) {
		GConfEntry *entry = (GConfEntry *) sl->data;
		const char *entry_name;

		entry_name = get_name (entry);
		retval->_buffer[n] = CORBA_string_dup (entry_name);
	}

	g_slist_free_full (slist, (GDestroyNotify) gconf_entry_unref);

	return retval;
}

static CORBA_TypeCode
impl_Bonobo_PropertyBag_getType (PortableServer_Servant  servant,
				 const CORBA_char       *key,
				 CORBA_Environment      *ev)
{
	BonoboConfigBag *cb = GET_BAG_FROM_SERVANT (servant);
	char            *path;
	GConfValue      *value;
	GConfValueType   type;
	GError          *err = NULL;

	if (strchr (key, '/')) {
		bonobo_exception_set (ev, ex_Bonobo_PropertyBag_NotFound);
		return CORBA_OBJECT_NIL;
	}

	path = g_strconcat (cb->path, "/", key, NULL);

	/* get type for the given key */
	value = gconf_client_get (cb->conf_client, path, &err);
	g_free (path);
	if (err) {
		bonobo_exception_general_error_set (ev, NULL, "%s", err->message);
		g_error_free (err);
		return CORBA_OBJECT_NIL;
	}
	if (value == NULL)
		return (CORBA_TypeCode)
			CORBA_Object_duplicate ((CORBA_Object) BONOBO_ARG_NULL, ev);

	type = value->type;
	gconf_value_free (value);

	switch (type) {
	case GCONF_VALUE_STRING :
		return (CORBA_TypeCode)
			CORBA_Object_duplicate ((CORBA_Object) BONOBO_ARG_STRING, ev);
	case GCONF_VALUE_INT :
		return (CORBA_TypeCode)
			CORBA_Object_duplicate ((CORBA_Object) BONOBO_ARG_LONG, ev);
	case GCONF_VALUE_FLOAT :
		return (CORBA_TypeCode)
			CORBA_Object_duplicate ((CORBA_Object) BONOBO_ARG_DOUBLE, ev);
	case GCONF_VALUE_BOOL :
		return (CORBA_TypeCode)
			CORBA_Object_duplicate ((CORBA_Object) BONOBO_ARG_BOOLEAN, ev);
	default :
		/* FIXME */
		break;
	}

	return CORBA_OBJECT_NIL;
}

static BonoboArg*
bonobo_arg_new_from_gconf_value (GConfValue *value)
{
        if (value == NULL)
                return bonobo_arg_new (BONOBO_ARG_NULL);
        
	switch (value->type) {
	case GCONF_VALUE_STRING : {
                const char *v = gconf_value_get_string (value);
		return bonobo_arg_new_from (BONOBO_ARG_STRING,
					    &v);
        }
	case GCONF_VALUE_INT : {
                CORBA_long v = gconf_value_get_int (value);
		return bonobo_arg_new_from (BONOBO_ARG_LONG, &v);
        }
	case GCONF_VALUE_FLOAT : {
                CORBA_double v = gconf_value_get_float (value);
		return bonobo_arg_new_from (BONOBO_ARG_DOUBLE, &v);
        }
	case GCONF_VALUE_BOOL : {
                CORBA_boolean v = gconf_value_get_bool (value);
		return bonobo_arg_new_from (BONOBO_ARG_BOOLEAN, &v);
        }
	default :
		return bonobo_arg_new (BONOBO_ARG_NULL);
	}
}

static CORBA_any *
impl_Bonobo_PropertyBag_getValue (PortableServer_Servant  servant,
				  const CORBA_char       *key,
				  CORBA_Environment      *ev)
{
	BonoboConfigBag *cb = GET_BAG_FROM_SERVANT (servant);
	char            *path;
	GConfValue      *value;
	CORBA_any       *retval;
	GError          *err = NULL;

	if (strchr (key, '/')) {
		bonobo_exception_set (ev, ex_Bonobo_PropertyBag_NotFound);
		return NULL;
	}

	path = g_strconcat (cb->path, "/", key, NULL);

	value = gconf_client_get (cb->conf_client, path, &err);
	g_free (path);
	if (err) {
		bonobo_exception_general_error_set (ev, NULL, "%s", err->message);
		g_error_free (err);
		return CORBA_OBJECT_NIL;
	}

	retval = bonobo_arg_new_from_gconf_value (value);
	if (value)
		gconf_value_free (value);

	return retval;
}

static void 
impl_Bonobo_PropertyBag_setValue (PortableServer_Servant  servant,
				  const CORBA_char       *key,
				  const CORBA_any        *value,
				  CORBA_Environment      *ev)
{
	BonoboConfigBag *cb = GET_BAG_FROM_SERVANT (servant);
	char            *path;
	GError          *err = NULL;
	
	if (strchr (key, '/')) {
		bonobo_exception_set (ev, ex_Bonobo_PropertyBag_NotFound);
		return;
	}

	path = g_strconcat (cb->path, "/", key, NULL);

	if (bonobo_arg_type_is_equal (value->_type, BONOBO_ARG_STRING, ev)) {
		gconf_client_set_string (cb->conf_client, path,
					 BONOBO_ARG_GET_STRING (value), &err);
	}
	else if (bonobo_arg_type_is_equal (value->_type, BONOBO_ARG_LONG, ev)) {
		gconf_client_set_int (cb->conf_client, path,
				      BONOBO_ARG_GET_LONG (value), &err);
	}
	else if (bonobo_arg_type_is_equal (value->_type, BONOBO_ARG_DOUBLE, ev)) {
		gconf_client_set_float (cb->conf_client, path,
					BONOBO_ARG_GET_DOUBLE (value), &err);
	}
	else if (bonobo_arg_type_is_equal (value->_type, BONOBO_ARG_BOOLEAN, ev)) {
		gconf_client_set_bool (cb->conf_client, path,
				       BONOBO_ARG_GET_BOOLEAN (value), &err);
	}
	else if (bonobo_arg_type_is_equal (value->_type, BONOBO_ARG_NULL, ev)) {
		gconf_client_unset (cb->conf_client, path, &err);
	}
	else {
		g_free (path);
		bonobo_exception_general_error_set (ev, NULL, "%s", _("Unknown type"));
		return;
	}

	g_free (path);

	if (err) {
		bonobo_exception_general_error_set (ev, NULL, "%s", err->message);
		g_error_free (err);
	}
}

static Bonobo_PropertySet *
impl_Bonobo_PropertyBag_getValues (PortableServer_Servant servant,
				   const CORBA_char       *filter,
				   CORBA_Environment      *ev)
{
	BonoboConfigBag *cb = GET_BAG_FROM_SERVANT (servant);
	char *path;
	Bonobo_PropertySet *retval;
	GSList *slist, *sl;
	GError *err = NULL;
	int length;
	int n;

	if (strchr (filter, '/')) {
		bonobo_exception_set (ev, ex_Bonobo_PropertyBag_NotFound);
		return NULL;
	}

	path = get_dir (cb, filter);

	/* get keys from GConf */
	slist = gconf_client_all_entries (cb->conf_client, path, &err);
	g_free (path);
	if (err) {
		bonobo_exception_general_error_set (ev, NULL, "%s", err->message);
		g_error_free (err);
		return CORBA_OBJECT_NIL;
	}

	/* create CORBA sequence */
	length = g_slist_length (slist);
	retval = Bonobo_PropertySet__alloc ();
	retval->_length = length;
	CORBA_sequence_set_release (retval, TRUE);
	retval->_buffer = CORBA_sequence_Bonobo_Pair_allocbuf (length);

	for (sl = slist, n = 0; n < length; sl = sl->next, n++) {
		GConfEntry *entry = (GConfEntry *) sl->data;
		BonoboArg *arg;
                GConfValue *value;

		retval->_buffer[n].name = CORBA_string_dup (get_name (entry));
                value = gconf_entry_get_value (entry);

                arg = bonobo_arg_new_from_gconf_value (value);
		CORBA_any__copy (&retval->_buffer[n].value, arg);
		bonobo_arg_release (arg);
	}

	g_slist_free_full (slist, (GDestroyNotify) gconf_entry_unref);

	return retval;
}

static void                  
impl_Bonobo_PropertyBag_setValues (PortableServer_Servant servant,
				   const Bonobo_PropertySet *set,
				   CORBA_Environment *ev)
{
	CORBA_unsigned_long i;

	for (i = 0; i < set->_length; i++) {
		impl_Bonobo_PropertyBag_setValue (servant, 
						  set->_buffer [i].name,
						  &set->_buffer [i].value, 
						  ev);
		if (BONOBO_EX (ev))
			return;
	}
}

static CORBA_any *
impl_Bonobo_PropertyBag_getDefault (PortableServer_Servant  servant,
				    const CORBA_char       *key,
				    CORBA_Environment      *ev)
{
	BonoboConfigBag *cb = GET_BAG_FROM_SERVANT (servant);
	char            *path;
	GConfValue      *value;
	CORBA_any       *retval;
	GError          *err = NULL;

	if (strchr (key, '/')) {
		bonobo_exception_set (ev, ex_Bonobo_PropertyBag_NotFound);
		return NULL;
	}

	path = g_strconcat (cb->path, "/", key, NULL);

	value = gconf_client_get_default_from_schema (cb->conf_client, path, &err);
	g_free (path);
	if (err) {
		bonobo_exception_general_error_set (ev, NULL, "%s", err->message);
		g_error_free (err);
		return CORBA_OBJECT_NIL;
	}

	retval = bonobo_arg_new_from_gconf_value (value);
	if (value)
		gconf_value_free (value);

	return retval;
}

/* The text that describes a key, taken from its schema. */
static CORBA_char *
get_description (BonoboConfigBag   *cb,
		 const CORBA_char  *key,
		 const char      *(*get_text) (const GConfSchema *schema),
		 CORBA_Environment *ev)
{
	char            *path;
	CORBA_char      *retval;
	GConfEntry      *entry;
	GConfSchema     *schema = NULL;
	const char      *schema_name, *text;
	GError          *err = NULL;

	if (strchr (key, '/')) {
		bonobo_exception_set (ev, ex_Bonobo_PropertyBag_NotFound);
		return NULL;
	}

	path = g_strconcat (cb->path, "/", key, NULL);
	entry = gconf_client_get_entry (cb->conf_client, path, NULL, TRUE, &err);
	g_free (path);

	schema_name = entry ? gconf_entry_get_schema_name (entry) : NULL;
	if (schema_name)
		schema = gconf_client_get_schema (cb->conf_client, schema_name, &err);
	if (entry)
		gconf_entry_unref (entry);
	if (err) {
		bonobo_exception_general_error_set (ev, NULL, "%s", err->message);
		g_error_free (err);
		return NULL;
	}

	/* CORBA has no NULL string. */
	text = schema ? get_text (schema) : NULL;
	retval = CORBA_string_dup (text ? text : "");
	if (schema)
		gconf_schema_free (schema);

	return retval;
}

static CORBA_char *
impl_Bonobo_PropertyBag_getDocTitle (PortableServer_Servant  servant,
				     const CORBA_char       *key,
				     CORBA_Environment      *ev)
{
	return get_description (GET_BAG_FROM_SERVANT (servant), key, gconf_schema_get_short_desc, ev);
}

static CORBA_char *
impl_Bonobo_PropertyBag_getDoc (PortableServer_Servant  servant,
				const CORBA_char       *key,
				CORBA_Environment      *ev)
{
	return get_description (GET_BAG_FROM_SERVANT (servant), key, gconf_schema_get_long_desc, ev);
}

static Bonobo_PropertyFlags
impl_Bonobo_PropertyBag_getFlags (PortableServer_Servant  servant,
				  const CORBA_char       *key,
				  CORBA_Environment      *ev)
{
	BonoboConfigBag      *cb = GET_BAG_FROM_SERVANT (servant);
	char                 *path;
	Bonobo_PropertyFlags  retval = 0;
	GConfEntry           *entry;
	GError               *err = NULL;

	if (strchr (key, '/')) {
		bonobo_exception_set (ev, ex_Bonobo_PropertyBag_NotFound);
		return 0;
	}

	path = g_strconcat (cb->path, "/", key, NULL);
	entry = gconf_client_get_entry (cb->conf_client, path, NULL, TRUE, &err);
	g_free (path);
	if (err) {
		bonobo_exception_general_error_set (ev, NULL, "%s", err->message);
		g_error_free (err);
		return 0;
	}

	retval |= Bonobo_PROPERTY_READABLE;
	if (gconf_entry_get_is_writable (entry))
		retval |= Bonobo_PROPERTY_WRITEABLE;

	gconf_entry_free (entry);

	return retval;
}

BonoboConfigBag *
bonobo_config_bag_new (const gchar *path)
{
	BonoboConfigBag *cb;
	size_t l;

	g_return_val_if_fail (path != NULL, NULL);

	cb = g_object_new (BONOBO_TYPE_CONFIG_BAG, NULL);

	if (path[0] == '/')
		cb->path = g_strdup (path);
	else
		cb->path = g_strconcat ("/", path, NULL);

	while ((l = strlen (cb->path)) > 1 && cb->path [l - 1] == '/')
		cb->path [l - 1] = '\0';

	cb->es = bonobo_event_source_new ();

	bonobo_object_add_interface (BONOBO_OBJECT (cb), 
				     BONOBO_OBJECT (cb->es));

	/* initialize GConf client */
	if (!gconf_is_initialized ())
		gconf_init (0, NULL, NULL);
	cb->conf_client = gconf_client_get_default ();

	return cb;
}

static void
bonobo_config_bag_class_init (BonoboConfigBagClass *class)
{
	GObjectClass *object_class = (GObjectClass *) class;
	POA_Bonobo_PropertyBag__epv *epv= &class->epv;
	
	parent_class = g_type_class_peek_parent (class);

	object_class->finalize = bonobo_config_bag_finalize;

	epv->getKeys       = impl_Bonobo_PropertyBag_getKeys;
	epv->getType       = impl_Bonobo_PropertyBag_getType;
	epv->getValue      = impl_Bonobo_PropertyBag_getValue;
	epv->setValue      = impl_Bonobo_PropertyBag_setValue;
	epv->getValues     = impl_Bonobo_PropertyBag_getValues;
	epv->setValues     = impl_Bonobo_PropertyBag_setValues;
	epv->getDefault    = impl_Bonobo_PropertyBag_getDefault;
	epv->getDocTitle   = impl_Bonobo_PropertyBag_getDocTitle;
	epv->getDoc        = impl_Bonobo_PropertyBag_getDoc;
	epv->getFlags      = impl_Bonobo_PropertyBag_getFlags;
}

static void
bonobo_config_bag_init (BonoboConfigBag *cb)
{
	/* nothing to do */
}

BONOBO_TYPE_FUNC_FULL (BonoboConfigBag, 
		       Bonobo_PropertyBag,
		       PARENT_TYPE,
		       bonobo_config_bag);

