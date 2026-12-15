with_display = find_program('with-display')
in_folder = find_program('in-folder')

test_port = executable('test-port',
	['test-port.c', plparser_builtins[1]],
	link_with: [libtotem_plparser, libbaconvideowidget],
	include_directories: [top_inc, include_directories('../src')],
	c_args: totem_cflags,
	dependencies: common_gnome_deps,
)

test('port',
	with_display,
	args: [in_folder, test_port],
	env: {
		'GNOME_VFS_MODULE_PATH': gnome_vfs_dep.get_variable('modules', default_value: ''),
		'GNOME_VFS_MODULE_CONFIG_PATH': gnome_vfs_dep.get_variable('module_config', default_value: ''),
	},
	suite: 'totem',
)
