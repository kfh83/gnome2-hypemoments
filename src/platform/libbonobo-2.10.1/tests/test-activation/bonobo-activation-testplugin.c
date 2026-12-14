#include <bonobo-activation/bonobo-activation.h>

#include "plugin.h"

static gpointer bonobo_activation_plugin_impl_ptr = NULL;

static void
plugin_test_impl (PortableServer_Servant  servant,
		  CORBA_Environment      *ev)
{
	bonobo_activation_plugin_unuse (bonobo_activation_plugin_impl_ptr);
}

static PortableServer_ServantBase__epv base_epv = { 0 };

static POA_Plugin__epv plugin_epv = {
	.doPluginTest = plugin_test_impl
};

static POA_Plugin__vepv plugin_vepv = {
	&base_epv,
	&plugin_epv
};

static POA_Plugin plugin_servant = {
	NULL,
	&plugin_vepv
};

static CORBA_Object
activate_plugin (PortableServer_POA  poa,
		 const char         *iid,
		 gpointer            impl_ptr,
		 CORBA_Environment  *ev)
{
	CORBA_Object objref;

	POA_Plugin__init (&plugin_servant, ev);

	bonobo_activation_plugin_use (&plugin_servant, impl_ptr);

	bonobo_activation_plugin_impl_ptr = impl_ptr;

	objref = PortableServer_POA_servant_to_reference (poa,
							  &plugin_servant,
							  ev);

	return objref;
}

static BonoboActivationPluginObject plugin_list[] = {
	{ .iid = "OAFIID:Plugin:20010713", .activate = activate_plugin },
	{ .iid = NULL }
};

const  BonoboActivationPlugin Bonobo_Plugin_info = {
	.plugin_object_list = plugin_list,
	.description = "Bonobo Activation Test Plugin"
};
