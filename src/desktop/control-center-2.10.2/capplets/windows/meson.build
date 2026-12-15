executable('gnome-window-properties',
	'gnome-window-properties.c',
	c_args: [
		'-DG_LOG_DOMAIN="window-properties"',
		'-DGNOME_WINDOW_MANAGER_MODULE_PATH="@0@"'.format(wm_module_dir),
		'-DGLADEDIR="@0@"'.format(gladedir),
		'-DPIXMAPDIR="@0@"'.format(pixmapsdir),
	],
	dependencies: [libcommon_dep, libwindow_settings_dep],
	install: true,
	install_rpath: install_rpath,
)

install_data('gnome-window-properties.glade', install_dir: gladedir)

window_desktop_in = configure_file(
	input: 'window-properties.desktop.in.in',
	output: 'window-properties.desktop.in',
	configuration: {'VERSION': meson.project_version()},
)
custom_target('window-properties.desktop',
	input: window_desktop_in,
	output: 'window-properties.desktop',
	command: [merge_command, '--desktop-style'],
	env: merge_env,
	install: true,
	install_dir: appsdir,
)
