test_port = executable(
	'test-port',
	['test-port.c', fr_marshal[1]] + fr_resources,
	include_directories: [root_inc, src_inc],
	c_args: fr_c_args + [
		'-DFR_SOURCE_DIR="@0@"'.format(meson.project_source_root()),
	],
	link_with: libfr_core,
	dependencies: fr_deps,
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
	suite: 'file-roller',
)
