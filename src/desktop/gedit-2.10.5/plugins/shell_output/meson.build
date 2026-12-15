shared_module(
	'shell_output',
	'shell_output.c',
	include_directories: [root_inc],
	c_args: plugin_c_args,
	dependencies: gedit_deps,
	override_options: ['b_lundef=false'],
	install: true,
	install_dir: plugindir,
	install_rpath: install_rpath,
)

install_data('shell_output.glade2', install_dir: plugin_gladedir)

custom_target(
	'shell_output.gedit-plugin',
	input: 'shell_output.gedit-plugin.desktop.in',
	output: 'shell_output.gedit-plugin',
	command: [intltool_merge, '--desktop-style', '--utf8', '--quiet', '--cache=@PRIVATE_DIR@/cache', po_dir, '@INPUT@', '@OUTPUT@'],
	env: {'LC_ALL': 'C.UTF-8'},
	install: true,
	install_dir: plugindir,
)
