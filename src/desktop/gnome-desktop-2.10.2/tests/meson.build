test('version-info', executable('test-version-info', 'version-info.c', version_info,
	include_directories: [root_inc, about_inc],
	dependencies: [common_deps, xml_dep],
))

gnomeui_dep = dependency('libgnomeui-2.0')
if gnomeui_dep.type_name() != 'internal'
	# The tools that start private servers belong to the source trees of the platform.
	subdir_done()
endif
gnomeui = subproject('libgnomeui')
foreach name : ['desktop-item', 'ditem-edit', 'hint']
	program = executable('test-' + name, name + '.c',
		include_directories: gnomeui.get_variable('test_headers'),
		dependencies: [gnome_desktop_dep, dependency('libbonoboui-2.0')],
	)
	test(name, gnomeui.get_variable('with_display'),
		args: [gnomeui.get_variable('run_bonobo').full_path(), gnomeui.get_variable('private_session'), program.full_path()],
		env: gnomeui.get_variable('test_env'),
		depends: [gnomeui.get_variable('servers'), program],
	)
endforeach
