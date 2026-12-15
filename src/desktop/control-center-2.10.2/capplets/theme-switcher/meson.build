executable('gnome-theme-manager',
	'gnome-theme-save.c',
	'gnome-theme-manager.c',
	'gnome-theme-details.c',
	'gnome-theme-installer.c',
	c_args: [
		'-DG_LOG_DOMAIN="theme-properties"',
		'-DGLADEDIR="@0@"'.format(gladedir),
		'-DDATADIR="@0@"'.format(datadir),
	],
	dependencies: [libcommon_dep, metacity_dep, libwindow_settings_dep],
	install: true,
	install_rpath: install_rpath,
)

install_data('theme-properties.glade', 'theme-install.glade', install_dir: gladedir)
install_data('theme-thumbnailing.png', install_dir: pixmapsdir)

theme_desktop_in = configure_file(
	input: 'gtk-theme-selector.desktop.in.in',
	output: 'gtk-theme-selector.desktop.in',
	configuration: {'VERSION': meson.project_version()},
)
custom_target('gtk-theme-selector.desktop',
	input: theme_desktop_in,
	output: 'gtk-theme-selector.desktop',
	command: [merge_command, '--desktop-style'],
	env: merge_env,
	install: true,
	install_dir: appsdir,
)
