test('skey', executable('test-skey', 'test-skey.c',
	include_directories: include_directories('../src/skey'),
	dependencies: glib_dep,
	link_with: skey,
))

python = import('python').find_installation()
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

source_dir = meson.project_source_root() / 'src'
test_env = environment({
	'BONOBO_ACTIVATION_SERVER': activation_server.full_path(),
	'DBUS_SYSTEM_BUS_ADDRESS': 'unix:path=/nonexistent',
	'GNOME_ACCESSIBILITY': '0',
	'GNOME_VFS_MODULE_PATH': vfs_dep.get_variable('modules', default_value: ''),
	'GNOME_VFS_MODULE_CONFIG_PATH': vfs_dep.get_variable('module_config', default_value: ''),
	'LANGUAGE': '',
	'LC_ALL': 'C.UTF-8',
	'SHELL': '/bin/sh',
	'TEST_GCONFTOOL': gconftool.full_path(),
	'TEST_SCHEMAS': schemas[0].full_path(),
	'TEST_TERMINAL': gnome_terminal.full_path(),
})
test_env.set('BONOBO_ACTIVATION_PATH',
	source_dir,
	dependency('libbonobo-2.0').get_variable('test_servers', default_value: ''),
)
test_env.set('LIBGLADE_MODULE_PATH',
	gnomeui_dep.get_variable('glade_modules', default_value: ''),
	dependency('libbonoboui-2.0').get_variable('glade_modules', default_value: ''),
)

test_terminal = static_library('test-terminal', 'in-terminal.c', terminal_sources,
	c_args: terminal_args + [
		'-DTERM_GLADE_DIR="@0@"'.format(source_dir),
		'-Dmain=terminal_main',
		# main() needs no prototype, but terminal_main() would
		'-Wno-missing-declarations',
		'-Wno-missing-prototypes',
	],
	include_directories: [root_inc, include_directories('../src')],
	dependencies: terminal_deps,
)

foreach name : ['child', 'dialogs', 'drops', 'factory', 'links', 'profiles', 'session']
	program = executable('test-' + name, 'test-' + name + '.c',
		include_directories: [root_inc, include_directories('../src')],
		dependencies: terminal_deps,
		link_with: [test_terminal, skey],
	)
	test(name, with_display,
		args: [run_bonobo.full_path(), python, '--', run_gconf.full_path(), gconfd.full_path(), gconftool.full_path(), program.full_path()],
		env: test_env,
		depends: [activation_server, gconfd, gconftool, gnome_terminal, program, schemas],
	)
endforeach
