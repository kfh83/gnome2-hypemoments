test_args = [
	'-DBONOBO_UI_INTERNAL',
	'-DG_LOG_DOMAIN="Bonobo"',
	'-DVERSION="@0@"'.format(meson.project_version()),
	'-DBONOBO_TOPSRCDIR="@0@"'.format(meson.project_source_root()),
]

# These open a window and wait for the user.
foreach name : ['events', 'filesel', 'focus', 'reparent', 'selector', 'sensitivity', 'toolbar', 'ui']
	executable('test-' + name, 'test-' + name + '.c', c_args: test_args, dependencies: bonoboui_dep)
endforeach
executable('test-moniker', 'test-moniker.c',
	c_args: test_args,
	dependencies: bonoboui_dep,
	install: true,
	install_rpath: install_rpath,
)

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

# The tests start the sample components from the build folder.
configure_file(
	input: '../samples/controls/Bonobo_Sample_Controls.server.in.in',
	output: 'Bonobo_Sample_Controls.server',
	configuration: {'SAMPLESDIR': meson.project_build_root() / 'samples/controls'},
)
configure_file(
	input: '../samples/canvdemo/CanvDemo.server.in.in',
	output: 'CanvDemo.server',
	configuration: {'SAMPLESDIR': meson.project_build_root() / 'samples/canvdemo'},
)

test_env = environment({
	'BONOBO_ACTIVATION_SERVER': activation_server.full_path(),
	'GNOME_ACCESSIBILITY': '0',
	'LC_ALL': 'C.UTF-8',
	'LANGUAGE': '',
})
test_env.set('BONOBO_ACTIVATION_PATH',
	meson.current_build_dir(),
	bonobo_dep.get_variable('test_servers'),
)

test_programs = {
	'control': executable('test-control', 'control/test-control.c', c_args: test_args, dependencies: bonoboui_dep),
}
foreach name : ['canvas', 'engine', 'node', 'remote', 'ui-auto', 'util', 'window']
	test_programs += {name: executable('test-' + name, 'test-' + name + '.c', c_args: test_args, dependencies: bonoboui_dep)}
endforeach
test_programs += {'control-life': executable('test-control-life', 'test-control-life.c', c_args: test_args, dependencies: [bonoboui_dep, x11_dep])}
test_programs += {'glade': executable('test-glade', 'test-glade.c', c_args: test_args, dependencies: [bonoboui_dep, libglade_dep])}
test_env.set('LIBGLADE_MODULE_PATH', meson.project_build_root() / 'glade')

# The session changes the current folder, so the programs need whole paths.
private_session = [python, '--', run_gconf.full_path(), gconfd.full_path(), gconftool.full_path()]
foreach name, program : test_programs
	test(name, with_display,
		args: [run_bonobo.full_path(), private_session, program.full_path()],
		env: test_env,
		depends: [activation_server, gconfd, gconftool, program, sample_components, glade_module],
	)
endforeach
