executable('gnome-font-properties',
	'main.c',
	c_args: [
		'-DG_LOG_DOMAIN="font-properties"',
		'-DGLADEDIR="@0@"'.format(gladedir),
		'-DPIXMAPDIR="@0@"'.format(pixmapsdir),
	],
	dependencies: [libcommon_dep, xft_dep, fontconfig_dep],
	install: true,
	install_rpath: install_rpath,
)

install_data('font-properties.glade', install_dir: gladedir)
install_data(
	'subpixel-rgb.png',
	'subpixel-bgr.png',
	'subpixel-vrgb.png',
	'subpixel-vbgr.png',
	install_dir: pixmapsdir,
)

font_desktop_in = configure_file(
	input: 'font-properties.desktop.in.in',
	output: 'font-properties.desktop.in',
	configuration: {'VERSION': meson.project_version()},
)
custom_target('font-properties.desktop',
	input: font_desktop_in,
	output: 'font-properties.desktop',
	command: [merge_command, '--desktop-style'],
	env: merge_env,
	install: true,
	install_dir: appsdir,
)
