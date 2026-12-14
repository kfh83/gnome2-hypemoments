test_programs = {}
foreach name : [
	'generic-factory',
	'test-event-source',
	'test-generic-factory',
	'test-main-loop',
	'test-moniker',
	'test-object',
	'test-properties-client',
	'test-properties-server',
	'test-registration-env',
	'test-server-restart',
	'test-storage-mem',
	'test-stream-mem',
	'test-thread',
	'test-types',
	'test-uniqapp',
]
	test_programs += {name: executable(name, name + '.c', dependencies: bonobo_dep)}
endforeach
# The cached stream is part of a loadable module, so the test compiles it in.
test_programs += {'test-stream-cache': executable('test-stream-cache',
	'test-stream-cache.c',
	'../monikers/bonobo-stream-cache.c',
	dependencies: bonobo_dep,
)}

subdir('test-activation')

run_test = files('run-test.py')
meson.override_find_program('bonobo-run-test', run_test)
activation_env = environment({
	'BONOBO_ACTIVATION_SERVER': activation_server.full_path(),
	'BONOBO_ACTIVATION_DEBUG_OUTPUT': '1',
})
# For the tests of other components that name an object by its moniker
configure_file(
	input: '../monikers/Bonobo_Moniker_std.server.in',
	output: 'Bonobo_Moniker_std.server',
	configuration: {'monikerdir': meson.project_build_root() / 'monikers'},
)

# Where the .server files are, and where the programs and modules they name are.
activation_env.set('BONOBO_ACTIVATION_PATH',
	meson.current_source_dir(),
	meson.current_source_dir() / 'test-activation',
	meson.project_build_root() / 'activation-server',
)
activation_env.prepend('PATH', meson.current_build_dir(), meson.current_build_dir() / 'test-activation')
activation_env.prepend('LD_LIBRARY_PATH', meson.current_build_dir() / 'test-activation')

foreach name : ['event-source', 'main-loop', 'moniker', 'object', 'registration-env', 'server-restart', 'storage-mem', 'stream-cache', 'stream-mem', 'thread', 'types']
	test(name, python,
		args: [run_test, test_programs['test-' + name]],
		env: activation_env,
		depends: [activation_server, moniker_std],
	)
endforeach
# The first instance becomes the server, and the second one talks to it.
test('uniqapp', python,
	args: [run_test, test_programs['test-uniqapp'], '--server', test_programs['test-uniqapp'], '--server-exits'],
	env: activation_env,
	depends: activation_server,
)
test('properties', python,
	args: [
		run_test, test_programs['test-properties-client'],
		'--server', test_programs['test-properties-server'], '--ready-file', 'iorfile',
	],
	env: activation_env,
	depends: activation_server,
)
test('generic-factory', python,
	args: [
		run_test, test_programs['test-generic-factory'], '--model', files('models/test-generic-factory.output'),
		'--server', test_programs['generic-factory'], '--server-model', files('models/generic-factory.output'),
	],
	env: activation_env,
	depends: activation_server,
)
test('activation', python,
	args: [run_test, activation_test],
	env: activation_env,
	depends: [activation_server, empty_server, test_plugin],
)
test('activation-async', python,
	args: [run_test, activation_test_async],
	env: activation_env,
	depends: [activation_server, empty_server, test_plugin],
)
