executable('gnome-display-properties',
	'main.c',
	c_args: [
		'-DG_LOG_DOMAIN="display-properties"',
		'-DGLADEDIR="@0@"'.format(gladedir),
		'-DPIXMAPDIR="@0@"'.format(pixmapsdir),
	],
	dependencies: [libcommon_dep, xrandr_dep, xrender_dep],
	install: true,
	install_rpath: install_rpath,
)

install_data('display-capplet.png', install_dir: iconsdir)
install_data('display-capplet.png', install_dir: datadir / 'pixmaps')

display_desktop_in = configure_file(
	input: 'display-properties.desktop.in.in',
	output: 'display-properties.desktop.in',
	configuration: {'VERSION': meson.project_version()},
)
custom_target('display-properties.desktop',
	input: display_desktop_in,
	output: 'display-properties.desktop',
	command: [merge_command, '--desktop-style'],
	env: merge_env,
	install: true,
	install_dir: appsdir,
)
