test_env = environment({
	'LC_ALL': 'C.UTF-8',
	'G_TEST_SRCDIR': meson.project_source_root(),
	# Both are empty when gnome-vfs is installed.
	'GNOME_VFS_MODULE_PATH': vfs_dep.get_variable('modules', default_value: ''),
	'GNOME_VFS_MODULE_CONFIG_PATH': vfs_dep.get_variable('module_config', default_value: ''),
})

menu_files = static_library('files', 'files.c', dependencies: [libgnome_menu_dep, vfs_dep, dependency('gio-2.0')])
foreach name : ['changes', 'entries', 'layout']
	program = executable('test-' + name, name + '.c', link_with: menu_files, dependencies: [libgnome_menu_dep, vfs_dep])
	test(name, program, env: test_env)
endforeach
