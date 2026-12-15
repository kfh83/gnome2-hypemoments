libaccessibility_keyboard = static_library('accessibility-keyboard',
	'accessibility-keyboard.c',
	c_args: ['-DG_LOG_DOMAIN="accessibility-keyboard-properties"'],
	dependencies: libcommon_dep,
)

executable('gnome-accessibility-keyboard-properties',
	'gnome-accessibility-keyboard-properties.c',
	c_args: ['-DG_LOG_DOMAIN="accessibility-keyboard-properties"'],
	link_with: libaccessibility_keyboard,
	dependencies: libcommon_dep,
	install: true,
	install_rpath: install_rpath,
)

install_data('gnome-accessibility-keyboard-properties.glade', install_dir: gladedir)
install_data(
	'accessibility-keyboard-togglekey.png',
	'accessibility-keyboard-mousekey.png',
	'accessibility-keyboard-slowkey.png',
	'accessibility-keyboard-stickykey.png',
	'accessibility-keyboard-bouncekey.png',
	install_dir: pixmapsdir,
)

access_kbd_desktop_in = configure_file(
	input: 'accessibility-keyboard.desktop.in.in',
	output: 'accessibility-keyboard.desktop.in',
	configuration: {'VERSION': meson.project_version()},
)
custom_target('accessibility-keyboard.desktop',
	input: access_kbd_desktop_in,
	output: 'accessibility-keyboard.desktop',
	command: [merge_command, '--desktop-style'],
	env: merge_env,
	install: true,
	install_dir: appsdir,
)
