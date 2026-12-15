executable('gnome-at-properties',
	'main.c',
	'at-startup-session.c',
	c_args: [
		'-DG_LOG_DOMAIN="at-properties"',
		'-DGLADEDIR="@0@"'.format(gladedir),
		'-DPIXMAPDIR="@0@"'.format(pixmapsdir),
	],
	dependencies: libcommon_dep,
	install: true,
	install_rpath: install_rpath,
)

install_data('at-enable-dialog.glade', install_dir: gladedir)
install_data('at-startup.png', 'at-support.png', install_dir: pixmapsdir)

at_desktop_in = configure_file(
	input: 'at-properties.desktop.in.in',
	output: 'at-properties.desktop.in',
	configuration: {'VERSION': meson.project_version()},
)
custom_target('at-properties.desktop',
	input: at_desktop_in,
	output: 'at-properties.desktop',
	command: [merge_command, '--desktop-style'],
	env: merge_env,
	install: true,
	install_dir: appsdir,
)
