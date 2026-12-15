session_inc = include_directories('../gnome-session')
gio_deps = [glib_dep, dependency('gio-unix-2.0')]
in_folder = find_program('in-folder', 'in_folder.py', dirs: meson.project_source_root() / '../../../tools')

test('environment', executable('test-environment',
	'test-environment.c',
	'../gnome-session/gsm-environment.c',
	c_args: [
		'-DBINDIR="/test/bin"',
		'-DSYSCONFDIR="/test/etc"',
		'-DDATADIR="/test/share"',
		'-DLIBDIR="/test/lib"',
	],
	include_directories: [root_inc, session_inc],
	dependencies: glib_dep,
))
test('proxy-file', in_folder, args: executable('test-proxy-file',
	'test-proxy-file.c',
	'../smproxy/save.c',
	include_directories: [root_inc, include_directories('../smproxy')],
	dependencies: [glib_dep, x11_dep, xt_dep, ice_dep, sm_dep, gnome_dep],
))

# The real login manager stays out of reach.
no_bus = 'unix:path=/nonexistent'

with_display = find_program('with-display', 'xvfb-run')
test('power', with_display,
	args: [in_folder, executable('test-power',
		'fake-logind.c',
		'test-power.c',
		'../gnome-session/gdm-logout-action.c',
		'../gnome-session/gsm-power-logind.c',
		'../gnome-session/gsm-power.c',
		c_args: ['-DG_LOG_DOMAIN="power"', '-DGDM_PROTOCOL_SOCKET_PATH=g_getenv ("TEST_GDM_SOCKET")'],
		include_directories: [root_inc, session_inc],
		dependencies: [gio_deps, gtk_dep, xau_dep],
	)],
	env: {'DBUS_SYSTEM_BUS_ADDRESS': no_bus},
)

python = import('python').find_installation()
run_bonobo = find_program('bonobo-run-test', required: false)
run_gconf = find_program('run-with-gconfd', required: false)
if not run_bonobo.found() or not run_gconf.found()
	# The tools that start private servers belong to the libbonobo and GConf source trees.
	subdir_done()
endif
activation_server = find_program('bonobo-activation-server')
gconfd = find_program('gconfd-2')
gconftool = find_program('gconftool-2')

test('screen', with_display,
	args: [run_gconf.full_path(), gconfd.full_path(), gconftool.full_path(), executable('test-screen',
		'test-screen.c',
		'../gnome-session/gsm-xrandr.c',
		include_directories: [root_inc, session_inc],
		dependencies: [gconf_dep, gtk_dep, x11_dep, xrandr_dep],
	)],
	depends: [gconfd, gconftool],
)

test_client = executable('client', 'client.c', dependencies: [glib_dep, ice_dep, sm_dep])
test_window = executable('window', 'window.c', dependencies: [glib_dep, x11_dep])
test_session = executable('test-session',
	'fake-logind.c',
	'test-session.c',
	dependencies: [gio_deps, gtk_dep, x11_dep, dependency('xtst')],
)
test_env = environment({
	'BONOBO_ACTIVATION_SERVER': activation_server.full_path(),
	'BONOBO_ACTIVATION_PATH': dependency('libbonobo-2.0').get_variable('test_servers', default_value: ''),
	'DBUS_SYSTEM_BUS_ADDRESS': no_bus,
	'GNOME_ACCESSIBILITY': '0',
	'GNOME_VFS_MODULE_PATH': dependency('gnome-vfs-2.0').get_variable('modules', default_value: ''),
	'GNOME_VFS_MODULE_CONFIG_PATH': dependency('gnome-vfs-2.0').get_variable('module_config', default_value: ''),
	'LANGUAGE': '',
	'LC_ALL': 'C.UTF-8',
	'TEST_CLIENT': test_client.full_path(),
	'TEST_CONFIG_DIR': get_option('prefix') / get_option('sysconfdir') / 'xdg',
	'TEST_GCONFTOOL': gconftool.full_path(),
	'TEST_PREFERENCES': session_clients['gnome-session-properties'].full_path(),
	'TEST_PROXY': gnome_smproxy.full_path(),
	'TEST_SAVE': session_clients['gnome-session-save'].full_path(),
	'TEST_SCHEMAS': schemas[0].full_path(),
	'TEST_SESSION': gnome_session.full_path(),
	'TEST_SPLASH': meson.project_source_root() / 'gnome-session' / 'gnome-splash.png',
	'TEST_WINDOW': test_window.full_path(),
})
test('session', with_display,
	args: [run_bonobo.full_path(), python, '--', run_gconf.full_path(), gconfd.full_path(), gconftool.full_path(), test_session.full_path()],
	env: test_env,
	depends: [
		activation_server,
		gconfd,
		gconftool,
		gnome_session,
		gnome_smproxy,
		schemas,
		session_clients['gnome-session-properties'],
		session_clients['gnome-session-save'],
		test_client,
		test_session,
		test_window,
	],
	timeout: 180,
)
