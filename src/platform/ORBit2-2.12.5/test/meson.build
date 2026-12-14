orb_internal_inc = include_directories('../src/orb')
test_idl_command = orbit_idl_command + ['@INPUT@', '@OUTPUT@', '--']

test_idl = {}
foreach name : ['dynany', 'echo', 'empty', 'test-any', 'test1']
	test_idl += {name: custom_target(
		input: name + '.idl',
		output: [name + '.h', name + '-common.c', name + '-skels.c', name + '-stubs.c'],
		command: test_idl_command,
	)}
endforeach

foreach name, idl : {'test-corbaloc': [], 'test-dynany': ['dynany'], 'test-giop': [], 'test-mem': ['test1']}
	sources = [name + '.c']
	foreach item : idl
		sources += test_idl[item]
	endforeach
	test(name, executable(name, sources, include_directories: orb_internal_inc, dependencies: orbit_dep))
endforeach
test('test-performance', executable('test-performance',
	'test-performance.c',
	test_idl['test1'][0],
	test_idl['test1'][1],
	test_idl['test1'][2],
	include_directories: orb_internal_inc,
	dependencies: orbit_dep,
))

foreach name, sources : {
	'test1': ['test1.c', test_idl['test1']],
	'echo-client': ['echo-client.c', test_idl['echo']],
	'echo-client-t': ['echo-client-t.c', test_idl['echo']],
	'echo-server': ['echo-server.c', 'echo-srv.c', test_idl['echo']],
	'empty-client': ['empty-client.c', test_idl['empty']],
	'empty-server': ['empty-server.c', test_idl['empty']],
	'test-any-client': ['test-any-client.c', test_idl['test-any']],
	'test-any-server': ['test-any-server.c', test_idl['test-any']],
}
	executable(name, sources, include_directories: orb_internal_inc, dependencies: orbit_dep)
endforeach

executable('ior-decode-2', 'ior-decode.c', dependencies: orbit_dep, install: true, install_rpath: install_rpath)
executable('typelib-dump', 'typelib-dump.c', dependencies: orbit_dep, install: true, install_rpath: install_rpath)

subdir('everything')
subdir('inhibit')
subdir('poa')
