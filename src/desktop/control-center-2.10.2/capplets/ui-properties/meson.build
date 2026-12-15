executable('gnome-ui-properties',
	'gnome-ui-properties.c',
	c_args: ['-DG_LOG_DOMAIN="ui-properties"'],
	dependencies: libcommon_dep,
	install: true,
	install_rpath: install_rpath,
)

install_data('gnome-ui-properties.glade', install_dir: gladedir)

ui_desktop_in = configure_file(
	input: 'gnome-ui-properties.desktop.in.in',
	output: 'gnome-ui-properties.desktop.in',
	configuration: {'VERSION': meson.project_version()},
)
custom_target('gnome-ui-properties.desktop',
	input: ui_desktop_in,
	output: 'gnome-ui-properties.desktop',
	command: [merge_command, '--desktop-style'],
	env: merge_env,
	install: true,
	install_dir: appsdir,
)
