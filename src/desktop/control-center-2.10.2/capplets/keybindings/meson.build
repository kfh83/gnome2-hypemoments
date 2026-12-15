executable('gnome-keybinding-properties',
	'gnome-keybinding-properties.c',
	'eggcellrendererkeys.c',
	'eggaccelerators.c',
	c_args: ['-DG_LOG_DOMAIN="keybinding-properties"'],
	dependencies: libcommon_dep,
	install: true,
	install_rpath: install_rpath,
)

install_data('gnome-keybinding-properties.glade', install_dir: gladedir)

keybinding_desktop_in = configure_file(
	input: 'keybinding.desktop.in.in',
	output: 'keybinding.desktop.in',
	configuration: {'VERSION': meson.project_version()},
)
custom_target('keybinding.desktop',
	input: keybinding_desktop_in,
	output: 'keybinding.desktop',
	command: [merge_command, '--desktop-style'],
	env: merge_env,
	install: true,
	install_dir: appsdir,
)
