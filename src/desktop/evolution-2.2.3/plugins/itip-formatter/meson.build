shared_module('org-gnome-itip-formatter',
	[
		'itip-formatter.c',
		'itip-view.c',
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
	input: 'org-gnome-itip-formatter.eplug.in',
	output: 'org-gnome-itip-formatter.eplug',
	configuration: eplug_conf,
	install: true,
	install_dir: plugindir,
)

install_data(
	'org-gnome-itip-formatter-errors.xml',
	install_dir: errordir,
)
