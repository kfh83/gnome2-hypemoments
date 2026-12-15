executable('gnome-mouse-properties',
	'gnome-mouse-properties.c',
	c_args: ['-DG_LOG_DOMAIN="mouse-properties"'],
	dependencies: [libcommon_dep, xcursor_dep],
	install: true,
	install_rpath: install_rpath,
)

install_data('gnome-mouse-properties.glade', install_dir: gladedir)
install_data(
	'double-click-on.png',
	'double-click-off.png',
	'double-click-maybe.png',
	'mouse-left.png',
	'mouse-right.png',
	'mouse-cursor-normal.png',
	'mouse-cursor-white.png',
	'mouse-cursor-normal-large.png',
	'mouse-cursor-white-large.png',
	install_dir: pixmapsdir,
)
install_data(
	'cursor-large.pcf',
	'cursor-white.pcf',
	'cursor-large-white.pcf',
	install_dir: datadir / 'gnome/cursor-fonts',
)

mouse_desktop_in = configure_file(
	input: 'gnome-settings-mouse.desktop.in.in',
	output: 'gnome-settings-mouse.desktop.in',
	configuration: {'VERSION': meson.project_version()},
)
custom_target('gnome-settings-mouse.desktop',
	input: mouse_desktop_in,
	output: 'gnome-settings-mouse.desktop',
	command: [merge_command, '--desktop-style'],
	env: merge_env,
	install: true,
	install_dir: appsdir,
)
