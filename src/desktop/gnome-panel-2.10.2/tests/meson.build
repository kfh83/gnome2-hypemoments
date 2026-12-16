panel_source = meson.project_source_root() / 'gnome-panel'
panel_inc = include_directories('../gnome-panel')
tray_source = files('../applets/notification_area/eggtraymanager.c')

test('completion', executable('test-completion', 'test-completion.c', '../gnome-panel/panel-run-completion.c',
	include_directories: [root_inc, panel_inc],
	dependencies: glib_dep,
))

with_display = find_program('with-display', 'xvfb-run')
test('tray', with_display,
	args: executable('test-tray', 'test-tray.c', tray_source, tray_marshal,
		c_args: '-DG_LOG_DOMAIN="notification-area-applet"',
		include_directories: [root_inc, include_directories('../applets/notification_area')],
		dependencies: [gtk_dep, x11_dep],
	),
	env: {'NO_AT_BRIDGE': '1'},
)

test('sni', with_display,
	args: executable('test-sni', 'test-sni.c', sni_sources,
		c_args: '-DG_LOG_DOMAIN="notification-area-applet"',
		include_directories: [root_inc, include_directories('../applets/notification_area')],
		dependencies: [gtk_dep, gio_dep],
	),
	env: {'NO_AT_BRIDGE': '1'},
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

# The applets start from the build folder.
applet_servers = []
applets = []
foreach name, program : applet_programs
	applets += program
	server = applet_server_files[name]
	applet_servers += custom_target(
		input: configure_file(
			input: '../applets' / name / server + '.in.in',
			output: server + '.in',
			configuration: {'LIBEXECDIR': meson.project_build_root() / 'applets' / name},
		),
		output: server,
		command: [merge_command, '--ba-style'],
		env: merge_env,
	)
endforeach

schema_paths = []
foreach schema : schemas
	schema_paths += schema.full_path()
endforeach
# the one that isn't generated
schema_paths += panel_source / 'panel-compatibility.schemas'
test_env = environment({
	'BONOBO_ACTIVATION_SERVER': activation_server.full_path(),
	'GNOME_ACCESSIBILITY': '0',
	'GNOME_VFS_MODULE_PATH': vfs_dep.get_variable('modules', default_value: ''),
	'GNOME_VFS_MODULE_CONFIG_PATH': vfs_dep.get_variable('module_config', default_value: ''),
	'LANGUAGE': '',
	'LC_ALL': 'C.UTF-8',
	'TEST_ENTRIES': meson.current_source_dir() / 'setup.entries',
	'TEST_GCONFTOOL': gconftool.full_path(),
})
test_env.set('BONOBO_ACTIVATION_PATH',
	meson.current_build_dir(),
	dependency('libbonobo-2.0').get_variable('test_servers', default_value: ''),
)
test_env.set('LIBGLADE_MODULE_PATH',
	dependency('libgnomeui-2.0').get_variable('glade_modules', default_value: ''),
	dependency('libbonoboui-2.0').get_variable('glade_modules', default_value: ''),
)
test_env.set('TEST_SCHEMAS', schema_paths)

test_panel = static_library('test-panel', 'session.c', panel_interface_sources, panel_generated,
	c_args: [
		'-DMENU_I_KNOW_THIS_IS_UNSTABLE',
		'-DGLADEDIR="@0@"'.format(panel_source),
		'-DDATADIR="@0@"'.format(panel_source),
	],
	include_directories: [root_inc, idl_inc, panel_inc],
	dependencies: panel_deps,
	link_with: libpanel,
)
test_programs = {}
foreach name : ['dialogs', 'panel', 'recent']
	test_programs += {name: executable('test-' + name, 'test-' + name + '.c', panel_generated,
		c_args: '-DMENU_I_KNOW_THIS_IS_UNSTABLE',
		include_directories: [root_inc, idl_inc, panel_inc],
		dependencies: panel_deps,
		link_with: test_panel,
	)}
endforeach

foreach name, program : test_programs
	test(name, with_display,
		# The session changes the current folder, so the programs need whole paths.
		args: [run_bonobo.full_path(), python, '--', run_gconf.full_path(), gconfd.full_path(), gconftool.full_path(), program.full_path()],
		env: test_env,
		depends: [activation_server, gconfd, gconftool, program, applet_servers, applets, schemas],
	)
endforeach
