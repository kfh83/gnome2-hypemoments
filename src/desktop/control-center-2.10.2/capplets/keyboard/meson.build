executable('gnome-keyboard-properties',
	'gnome-keyboard-properties.c',
	'gnome-keyboard-properties-xkb.c',
	'gnome-keyboard-properties-xkbmc.c',
	'gnome-keyboard-properties-xkblt.c',
	'gnome-keyboard-properties-xkbot.c',
	'gnome-keyboard-properties-xkbpv.c',
	c_args: ['-DG_LOG_DOMAIN="keyboard-properties"'],
	dependencies: [libcommon_dep, libgswitchit_dep, libkbdraw_dep, xkl_dep, xkbfile_dep],
	install: true,
	install_rpath: install_rpath,
)

install_data('gnome-keyboard-properties.glade', install_dir: gladedir)
install_data(
	'keyboard-repeat.png',
	'keyboard-cursor.png',
	'keyboard-volume.png',
	'keyboard-bell.png',
	install_dir: pixmapsdir,
)

keyboard_desktop_in = configure_file(
	input: 'keyboard.desktop.in.in',
	output: 'keyboard.desktop.in',
	configuration: {'VERSION': meson.project_version()},
)
custom_target('keyboard.desktop',
	input: keyboard_desktop_in,
	output: 'keyboard.desktop',
	command: [merge_command, '--desktop-style'],
	env: merge_env,
	install: true,
	install_dir: appsdir,
)
