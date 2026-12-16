bg_args = [
	'-DG_LOG_DOMAIN="background-properties"',
	'-DWALLPAPER_DATADIR="@0@"'.format(datadir / 'gnome-background-properties'),
]

libgnomewp = static_library('gnomewp',
	'gnome-wp-item.c',
	'gnome-wp-utils.c',
	'gnome-wp-xml.c',
	c_args: bg_args,
	dependencies: [libcommon_dep, xml_dep, math_dep],
)

executable('gnome-background-properties',
	'gnome-wp-capplet.c',
	'gnome-wp-info.c',
	c_args: bg_args,
	link_with: libgnomewp,
	dependencies: [libcommon_dep, xml_dep, math_dep],
	install: true,
	install_rpath: install_rpath,
)

install_data('gnome-background-properties.glade', install_dir: gladedir)
install_emptydir(datadir / 'gnome-background-properties')

bg_desktop_in = configure_file(
	input: 'background.desktop.in.in',
	output: 'background.desktop.in',
	configuration: {'VERSION': meson.project_version()},
)
custom_target('background.desktop',
	input: bg_desktop_in,
	output: 'background.desktop',
	command: [merge_command, '--desktop-style'],
	env: merge_env,
	install: true,
	install_dir: appsdir,
)
