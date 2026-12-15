executable('gnome-default-applications-properties',
	'gnome-default-applications-properties.c',
	c_args: ['-DG_LOG_DOMAIN="default-applications-properties"'],
	dependencies: libcommon_dep,
	install: true,
	install_rpath: install_rpath,
)

install_data('gnome-default-applications-properties.glade', install_dir: gladedir)

defapp_desktop_in = configure_file(
	input: 'default-applications.desktop.in.in',
	output: 'default-applications.desktop.in',
	configuration: {'VERSION': meson.project_version()},
)
custom_target('default-applications.desktop',
	input: defapp_desktop_in,
	output: 'default-applications.desktop',
	command: [merge_command, '--desktop-style'],
	env: merge_env,
	install: true,
	install_dir: appsdir,
)
