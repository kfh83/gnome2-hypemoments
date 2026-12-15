control_center_resources = gnome.compile_resources(
	'control-center-resources',
	'control-center.gresource.xml',
	c_name: 'control_center',
)

executable('gnome-control-center',
	'control-center-categories.c',
	'control-center.c',
	'gnomecc-rounded-rect.c',
	'gnomecc-event-box.c',
	control_center_resources,
	c_args: [
		'-DGNOMELOCALEDIR="@0@"'.format(localedir),
		'-DGNOMECC_ICONS_DIR="@0@"'.format(iconsdir),
	],
	include_directories: root_inc,
	dependencies: [common_deps, gnome_menu_dep, math_dep],
	install: true,
	install_rpath: install_rpath,
)

install_data('gnome-control-center.png', install_dir: datadir / 'icons/hicolor/48x48/apps')

gnomecc_desktop_in = configure_file(
	input: 'gnomecc.desktop.in.in',
	output: 'gnomecc.desktop.in',
	configuration: {'VERSION': meson.project_version()},
)
custom_target('gnomecc.desktop',
	input: gnomecc_desktop_in,
	output: 'gnomecc.desktop',
	command: [merge_command, '--desktop-style'],
	env: merge_env,
	install: true,
	install_dir: appsdir,
)
