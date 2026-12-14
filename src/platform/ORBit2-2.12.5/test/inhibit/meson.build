inhibit_sources = ['test-inhibit.c']
foreach name : ['baa', 'foo']
	inhibit_sources += custom_target(
		input: name + '.idl',
		output: [name + '.h', name + '-common.c', name + '-skels.c', name + '-stubs.c'],
		command: test_idl_command + ['-I' + meson.current_source_dir()],
		depend_files: files('baa.idl', 'foo.idl'),
	)
endforeach
test('test-inhibit', executable('test-inhibit', inhibit_sources, dependencies: orbit_dep))
