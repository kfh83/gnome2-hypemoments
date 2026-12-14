idl_inc = '-I' + meson.current_source_dir()

# The interfaces that the activation library needs. Each one gets its own source files.
activation_idls = files(
	'Bonobo_Unknown.idl',
	'Bonobo_GenericFactory.idl',
	'Bonobo_Activation_types.idl',
	'Bonobo_ObjectDirectory.idl',
	'Bonobo_ActivationContext.idl',
)
install_data(activation_idls, install_dir: datadir / 'idl/bonobo-activation-2.0')

# Bonobo.idl includes all the others.
bonobo_main_idl = files('Bonobo.idl')
bonobo_idls = files(
	'Bonobo.idl',
	'Bonobo_Application.idl',
	'Bonobo_Canvas.idl',
	'Bonobo_Clipboard.idl',
	'Bonobo_Context.idl',
	'Bonobo_Control.idl',
	'Bonobo_Embeddable.idl',
	'Bonobo_Exception.idl',
	'Bonobo_Gdk.idl',
	'Bonobo_ItemContainer.idl',
	'Bonobo_Listener.idl',
	'Bonobo_Moniker.idl',
	'Bonobo_Persist.idl',
	'Bonobo_Print.idl',
	'Bonobo_Property.idl',
	'Bonobo_Storage.idl',
	'Bonobo_UI.idl',
	'Bonobo_Zoomable.idl',
)
install_data(bonobo_idls, install_dir: datadir / 'idl/bonobo-2.0')

# The type library, through which language bindings find the interfaces at run time.
bonobo_imodule = custom_target(
	input: bonobo_main_idl,
	output: ['Bonobo.h', 'Bonobo-common.c', 'Bonobo-imodule.c'],
	command: [
		orbit_idl, '--imodule', '--output-dir', '@OUTDIR@', idl_inc,
		'-D__Bonobo_COMPILATION',
		'-D__Bonobo_Unknown_COMPILATION',
		'-D__Bonobo_GenericFactory_COMPILATION',
		'-D__Bonobo_Activation_types_COMPILATION',
		'@INPUT@',
	],
	depend_files: [bonobo_idls, activation_idls],
)
shared_module('Bonobo_module',
	bonobo_imodule[2],
	name_prefix: '',
	dependencies: [glib_dep, orbit_dep],
	install: true,
	install_rpath: install_rpath,
	install_dir: libdir / 'orbit-2.0',
)
