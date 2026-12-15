shared_module(
	'nautilus-fileroller',
	'nautilus-fileroller.c',
	'fileroller-module.c',
	include_directories: [root_inc],
	c_args: [
		'-DFR_DATADIR="@0@"'.format(datadir),
		'-DGNOMELOCALEDIR="@0@"'.format(localedir),
	],
	dependencies: [nautilus_ext_dep, glib_dep],
	install: true,
	install_dir: libdir / 'nautilus/extensions-1.0',
	install_rpath: install_rpath,
)
