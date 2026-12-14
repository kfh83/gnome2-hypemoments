with_display = find_program('with-display', 'xvfb-run')
run_bonobo = find_program('bonobo-run-test', required: false)
run_gconf = find_program('run-with-gconfd', required: false)
if not run_bonobo.found() or not run_gconf.found()
	# The tools that start private servers belong to the libbonobo and GConf source trees.
	subdir_done()
endif
activation_server = find_program('bonobo-activation-server')
gconfd = find_program('gconfd-2')
gconftool = find_program('gconftool-2')

test_env = environment({
	'BONOBO_ACTIVATION_SERVER': activation_server.full_path(),
	'GNOME_ACCESSIBILITY': '0',
	'LC_ALL': 'C.UTF-8',
	'LANGUAGE': '',
})
test_env.set('BONOBO_ACTIVATION_PATH', meson.current_build_dir())
test_env.set('LIBGLADE_MODULE_PATH',
	meson.project_build_root() / 'glade',
	dependency('libbonoboui-2.0').get_variable('glade_modules'),
)
test_env.set('GNOME_VFS_MODULE_PATH', vfs_dep.get_variable('modules', default_value: ''))
test_env.set('GNOME_VFS_MODULE_CONFIG_PATH', vfs_dep.get_variable('module_config', default_value: ''))
test_env.unset('SESSION_MANAGER')

test_headers = include_directories('.')
test_programs = {}
foreach name : ['about', 'drop', 'icon-list', 'mdi', 'menus', 'start', 'thumbnail']
	test_programs += {name: executable('test-' + name, 'test-' + name + '.c', dependencies: [gnomeui_dep, vfs_dep])}
endforeach
test_programs += {
	'glade': executable('test-glade', 'test-glade.c', dependencies: [gnomeui_dep, libglade_dep]),
	'session': executable('test-session', 'test-session.c', 'session-manager.c', dependencies: [gnomeui_dep, sm_deps]),
}

# The session changes the current folder, so the programs need whole paths.
private_session = [python, '--', run_gconf.full_path(), gconfd.full_path(), gconftool.full_path()]
servers = [activation_server, gconfd, gconftool]
foreach name, program : test_programs
	test(name, with_display,
		args: [run_bonobo.full_path(), private_session, program.full_path()],
		env: test_env,
		depends: [servers, program, glade_module],
	)
endforeach

accessible_env = test_env
accessible_env.set('GNOME_ACCESSIBILITY', '1')
test('accessibility', with_display,
	args: [run_bonobo.full_path(), private_session, test_programs['start'].full_path()],
	env: accessible_env,
	depends: [servers, test_programs['start']],
)

sound_files = dependency('libgnome-2.0').get_variable('test_files', default_value: '')
if sound_files != ''
	test_sound = executable('test-sound', 'test-sound.c', c_args: '-I' + sound_files, dependencies: gnomeui_dep)
	sound_env = test_env
	# Sounds go to a file instead of a device.
	sound_env.set('CANBERRA_DRIVER', 'alsa')
	sound_env.set('ALSA_CONFIG_PATH', sound_files / 'alsa.conf')
	test('sound', with_display,
		args: [run_bonobo.full_path(), private_session, test_sound.full_path()],
		env: sound_env,
		depends: [servers, test_sound],
	)
endif

crash_module = shared_module('crash-module', 'crash-module.c', dependencies: gnomeui_dep)
crashes = executable('crashes', 'crashes.c', dependencies: gnomeui_dep)
test('crash', with_display,
	args: [run_bonobo.full_path(), private_session, python, meson.current_source_dir() / 'check_crash.py',
		gnome_segv.full_path(), crash_module.full_path(), crashes.full_path()],
	env: test_env,
	depends: [servers, gnome_segv, crash_module, crashes],
)
