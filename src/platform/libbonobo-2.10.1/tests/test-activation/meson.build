test_idl = {}
foreach name : ['empty', 'plugin']
	test_idl += {name: custom_target(
		input: name + '.idl',
		output: [name + '.h', name + '-common.c', name + '-skels.c', name + '-stubs.c'],
		command: [orbit_idl, '--output-dir', '@OUTDIR@', '@INPUT@'],
	)}
endforeach

test_plugin = shared_module('test-plugin',
	'bonobo-activation-testplugin.c',
	test_idl['plugin'],
	dependencies: bonobo_dep,
)
empty_server = executable('bonobo-activation-empty-server', 'empty-server.c', test_idl['empty'], dependencies: [bonobo_dep, popt_dep])
activation_test = executable('bonobo-activation-test', 'bonobo-activation-test.c', test_idl['empty'], test_idl['plugin'], dependencies: bonobo_dep)
activation_test_async = executable('bonobo-activation-test-async', 'bonobo-activation-test-async.c', dependencies: bonobo_dep)
executable('bonobo-activation-run-query',
	'bonobo-activation-run-query.c',
	test_idl['empty'],
	dependencies: [bonobo_dep, popt_dep],
	install: true,
	install_rpath: install_rpath,
)
