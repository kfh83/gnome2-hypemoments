shared_module('org-gnome-evolution-bbdb',
	[
		'bbdb.c',
		'gaimbuddies.c',
	],
	shell_idl[0],
	link_with: [libeutil, libemiscwidgets],
	include_directories: [top_inc, shell_inc, widgets_misc_inc, include_directories('.')],
	c_args: [
		'-DEVOLUTION_GLADEDIR="' + gladedir + '"',
		'-DEVOLUTION_LOCALEDIR="' + localedir + '"',
		'-DEVOLUTION_DATADIR="' + datadir + '"',
	],
	dependencies: common_deps,
	install: true,
	install_dir: plugindir,
	install_rpath: install_rpath,
)

configure_file(
	input: 'org-gnome-evolution-bbdb.eplug.in',
	output: 'org-gnome-evolution-bbdb.eplug',
	configuration: eplug_conf,
	install: true,
	install_dir: plugindir,
)
