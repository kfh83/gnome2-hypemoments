executable('gnome-network-preferences',
	'gnome-network-preferences.c',
	c_args: ['-DG_LOG_DOMAIN="network-properties"'],
	dependencies: libcommon_dep,
	install: true,
	install_rpath: install_rpath,
)

install_data('gnome-network-preferences.glade', install_dir: gladedir)

network_desktop_in = configure_file(
	input: 'gnome-network-preferences.desktop.in.in',
	output: 'gnome-network-preferences.desktop.in',
	configuration: {'VERSION': meson.project_version()},
)
custom_target('gnome-network-preferences.desktop',
	input: network_desktop_in,
	output: 'gnome-network-preferences.desktop',
	command: [merge_command, '--desktop-style'],
	env: merge_env,
	install: true,
	install_dir: appsdir,
)
