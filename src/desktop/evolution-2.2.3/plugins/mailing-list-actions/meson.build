shared_module('org-gnome-mailing-list-actions',
	[
		'mailing-list-actions.c',
	],
	shell_idl[0],
	html_editor_idl[0],
	link_with: [libeutil, libemiscwidgets],
	include_directories: [top_inc, shell_inc, composer_inc, widgets_misc_inc, include_directories('.')],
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
	input: 'org-gnome-mailing-list-actions.eplug.in',
	output: 'org-gnome-mailing-list-actions.eplug',
	configuration: eplug_conf,
	install: true,
	install_dir: plugindir,
)

install_data(
	'org-gnome-mailing-list-actions.xml',
	install_dir: plugindir,
)

install_data(
	'org-gnome-mailing-list-actions-errors.xml',
	install_dir: errordir,
)
