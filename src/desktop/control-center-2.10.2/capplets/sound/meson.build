executable('gnome-sound-properties',
	'sound-properties-capplet.c',
	c_args: ['-DG_LOG_DOMAIN="sound-properties"'],
	dependencies: [libcommon_dep, libsounds_dep],
	install: true,
	install_rpath: install_rpath,
)

install_data('sound-properties.glade', install_dir: gladedir)
install_data('visual-bell.png', install_dir: pixmapsdir)

sound_desktop_in = configure_file(
	input: 'gnome-settings-sound.desktop.in.in',
	output: 'gnome-settings-sound.desktop.in',
	configuration: {'VERSION': meson.project_version()},
)
custom_target('gnome-settings-sound.desktop',
	input: sound_desktop_in,
	output: 'gnome-settings-sound.desktop',
	command: [merge_command, '--desktop-style'],
	env: merge_env,
	install: true,
	install_dir: appsdir,
)
