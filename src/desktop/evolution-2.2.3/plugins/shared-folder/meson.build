shared_module('org-gnome-shared-folder',
	[
		'share-folder-common.c',
		'share-folder.c',
		'install-shared.c',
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
	input: 'org-gnome-shared-folder.eplug.in',
	output: 'org-gnome-shared-folder.eplug',
	configuration: eplug_conf,
	install: true,
	install_dir: plugindir,
)

install_data(
	'org-gnome-shared-folder-errors.xml',
	install_dir: errordir,
)

install_data(
	'properties.glade',
	install_dir: gladedir,
)
