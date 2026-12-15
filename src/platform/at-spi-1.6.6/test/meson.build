foreach prog : [
	'test-simple',
	'at',
	'app',
	'simple-at',
	'stress-test',
	'keysynth-demo',
	'key-listener-test',
	'event-listener-test',
	'window-listener-test',
	'screen-review-test',
	'keypad-test',
	'keysynth-test',
	'login-helper-client-test',
	'login-helper-server-test',
]
	executable(prog,
		prog + '.c',
		include_directories: [top_inc],
		dependencies: [libspi_dep, libcspi_dep, libloginhelper_dep, libbonobo_dep, atk_dep, gtk_dep, gail_dep, x11_dep, xi_dep],
		c_args: ['-DSPI_DEBUG'],
	)
endforeach

dl_dep = cc.find_library('dl', required: false)
test_port = executable('test-port',
	'test-port.c',
	include_directories: [top_inc],
	dependencies: [libspi_dep, libcspi_dep, libloginhelper_dep, libbonobo_dep, atk_dep, gtk_dep, dl_dep],
)

with_display = find_program('with-display')
run_bonobo = find_program('bonobo-run-test', required: false)
activation_server = find_program('bonobo-activation-server', required: false)

if run_bonobo.found() and activation_server.found()
	test_server_file = configure_file(
		input: '../registryd/Accessibility_Registry.server.in.in',
		output: 'Accessibility_Registry.server',
		configuration: {
			'REGISTRYD_PATH': meson.project_build_root() / 'registryd',
		},
	)
	test_env = environment({
		'BONOBO_ACTIVATION_SERVER': activation_server.full_path(),
		'BONOBO_ACTIVATION_PATH': meson.current_build_dir(),
	})
	test('test-port', with_display,
		args: [
			run_bonobo,
			'--server', at_spi_registryd.full_path(),
			test_port.full_path(),
			'--',
			atk_bridge_mod.full_path(),
			accessibility_mod.full_path(),
			loginhelper_mod.full_path(),
		],
		env: test_env,
		depends: [at_spi_registryd, atk_bridge_mod, accessibility_mod, loginhelper_mod],
	)
endif
