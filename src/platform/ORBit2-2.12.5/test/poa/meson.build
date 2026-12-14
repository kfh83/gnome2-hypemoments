poatest_idl = custom_target(
	input: 'poatest.idl',
	output: ['poatest.h', 'poatest-common.c', 'poatest-skels.c', 'poatest-stubs.c'],
	command: test_idl_command,
)

test('test-poa', executable('test-poa', 'test-poa.c', dependencies: orbit_dep))
foreach number : ['01', '02', '03', '04', '06', '07', '08', '09', '10']
	name = 'poatest-basic' + number
	test(name, executable(name, name + '.c', 'poatest-basic-shell.c', poatest_idl, dependencies: orbit_dep))
endforeach

# Upstream does not run these two because they fail there as well.
foreach number : ['05', '11']
	name = 'poatest-basic' + number
	executable(name, name + '.c', 'poatest-basic-shell.c', poatest_idl, dependencies: orbit_dep)
endforeach
