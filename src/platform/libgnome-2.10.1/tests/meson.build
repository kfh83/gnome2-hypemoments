run_bonobo = find_program('bonobo-run-test', required: false)
run_gconf = find_program('run-with-gconfd', required: false)
if not run_bonobo.found() or not run_gconf.found()
	# The tools that start private servers belong to the libbonobo and GConf source trees.
	subdir_done()
endif
activation_server = find_program('bonobo-activation-server')
gconfd = find_program('gconfd-2')
gconftool = find_program('gconftool-2')

# The tests load the module from the build folder.
configure_file(
	input: '../monikers/GNOME_Moniker_std.server.in.in',
	output: 'GNOME_Moniker_std.server',
	configuration: {'MONIKER_LIBDIR': meson.project_build_root() / 'monikers'},
)
test_module = shared_library('test-libgnome-module', 'module.c', dependencies: libgnome_dep, version: '0.0.0')

test_env = environment({
	'BONOBO_ACTIVATION_SERVER': activation_server.full_path(),
	'GNOME_ACCESSIBILITY': '0',
	'LC_ALL': 'C.UTF-8',
	'LANGUAGE': '',
	# Sounds go to a file instead of a device.
	'CANBERRA_DRIVER': 'alsa',
	'ALSA_CONFIG_PATH': meson.current_source_dir() / 'alsa.conf',
})
test_env.set('BONOBO_ACTIVATION_PATH', meson.current_build_dir())
test_env.prepend('LD_LIBRARY_PATH', meson.current_build_dir())

test_programs = {}
foreach name : ['config', 'exec', 'help', 'moniker', 'program', 'triggers']
	test_programs += {name: executable('test-' + name, 'test-' + name + '.c', dependencies: libgnome_dep)}
endforeach
if canberra_dep.found()
	test_programs += {'sound': executable('test-sound', 'test-sound.c', dependencies: libgnome_dep)}
endif
# The folder of the scores is fixed when the library is built, so the test compiles the code in with a folder of its own.
test_programs += {'score': executable('test-score',
	'test-score.c',
	'../libgnome/gnome-score.c',
	c_args: '-DLIBGNOME_LOCALSTATEDIR="."',
	dependencies: libgnome_dep,
)}

# The session changes the current folder, so the programs need whole paths.
private_session = [python, '--', run_gconf.full_path(), gconfd.full_path(), gconftool.full_path()]
foreach name, program : test_programs
	test(name, run_bonobo,
		args: [private_session, program.full_path()],
		env: test_env,
		depends: [activation_server, gconfd, gconftool, moniker_extra, program, test_module],
	)
endforeach
test('open', run_bonobo,
	args: [private_session, python, meson.current_source_dir() / 'check_open.py', gconftool.full_path(), gnome_open.full_path()],
	env: test_env,
	depends: [activation_server, gconfd, gconftool, gnome_open],
)
