test_port = executable(
	'test-port',
	'test-port.c',
	libeog_marshal[1],
	include_directories: [root_inc, libeog_inc, jpegutils_inc],
	c_args: [
		'-DGNOMELOCALEDIR="@0@"'.format(localedir),
		'-DHAVE_COLLECTION',
		'-DDATADIR="@0@"'.format(datadir),
		'-DEOG_SOURCE_DIR="@0@"'.format(meson.project_source_root()),
	],
	link_with: [libeog, libeog_jpegutils],
	dependencies: eog_deps,
)

with_display = find_program('with-display', 'with_display.py', dirs: tools_dir)
in_folder = find_program('in-folder', 'in_folder.py', dirs: tools_dir)

glade_modules = libgnomeui_dep.get_variable('glade_modules', default_value: '')
bonoboui_glade = dependency('libbonoboui-2.0').get_variable('glade_modules', default_value: '')
glade_path = ':'.join([glade_modules, bonoboui_glade])

test(
	'port',
	with_display,
	args: [in_folder, test_port],
	env: {
		'LIBGLADE_MODULE_PATH': glade_path,
		'GNOME_VFS_MODULE_PATH': gnome_vfs_dep.get_variable('modules', default_value: ''),
		'GNOME_VFS_MODULE_CONFIG_PATH': gnome_vfs_dep.get_variable('module_config', default_value: ''),
	},
	suite: 'eog',
)
