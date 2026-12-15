test_port = executable(
	'test-port',
	'test-port.c',
	include_directories: [root_inc, gedit_inc],
	c_args: gedit_c_args + [
		'-DGEDIT_SOURCE_DIR="@0@"'.format(meson.project_source_root()),
	],
	link_with: [libgedit],
	dependencies: gedit_deps,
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
	},
	suite: 'gedit',
)
