everything_idl = custom_target(
	input: 'everything.idl',
	output: [
		'everything.h', 'everything-common.c', 'everything-skels.c', 'everything-stubs.c', 'everything-imodule.c',
	],
	command: test_idl_command + ['--add-imodule'],
)
everything_sources = [everything_idl[0], everything_idl[1], everything_idl[2], everything_idl[3]]

# The client and the server each include the servant sources.
everything_programs = []
foreach name : ['client', 'server']
	everything_programs += executable(name, name + '.c', everything_sources,
		c_args: '-DTEST_SRCDIR="@0@"'.format(meson.current_source_dir()),
		include_directories: orb_internal_inc,
		dependencies: imodule_dep,
	)
endforeach

everything_module = shared_module('Everything_module', everything_idl[0], everything_idl[4],
	name_prefix: '',
	dependencies: orbit_dep,
	install: true,
	install_rpath: install_rpath,
	install_dir: typelib_dir,
)

test('everything', find_program('test.sh'),
	depends: [everything_programs, everything_module],
	env: {'ORBIT_TYPELIB_PATH': meson.current_build_dir()},
	workdir: meson.current_build_dir(),
	is_parallel: false,
	timeout: 300,
)
