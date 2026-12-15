gpui_test_progs = {}
foreach name : ['test-dialog', 'test-preview', 'simple']
	gpui_test_progs += {
		name: executable(name,
			name + '.c',
			c_args: [
				'-DWE_ARE_LIBGNOMEPRINT_INTERNALS',
				'-DGNOMELOCALEDIR="@0@"'.format(localedir),
				'-DBINDIR="@0@"'.format(bindir),
				'-DDATADIR="@0@"'.format(datadir),
			],
			include_directories: [top_inc],
			link_with: libgnomeprintui,
			dependencies: gpui_deps + [popt_dep],
		)
	}
endforeach

test_libgnomeprintui = executable('test-libgnomeprintui',
	'test-libgnomeprintui.c',
	c_args: [
		'-DWE_ARE_LIBGNOMEPRINT_INTERNALS',
		'-DGNOMELOCALEDIR="@0@"'.format(localedir),
		'-DBINDIR="@0@"'.format(bindir),
		'-DDATADIR="@0@"'.format(datadir),
	],
	include_directories: [top_inc],
	link_with: libgnomeprintui,
	dependencies: gpui_deps,
)

gpui_test_env = environment()
gpui_test_env.set('GNOME_PRINT_DATA_DIR', libgnomeprint_dep.get_variable('build_datadir'))
gpui_test_env.set('GNOME_PRINT_MODULES_DIR', libgnomeprint_dep.get_variable('build_modulesdir'))
gpui_test_env.set('CUPS_SERVER', '/nonexistent')

test('unit',
	with_display,
	args: [test_libgnomeprintui.full_path()],
	env: gpui_test_env,
	depends: [test_libgnomeprintui],
	suite: 'libgnomeprintui',
)

test('preview',
	with_display,
	args: [gpui_test_progs['test-preview'].full_path(), '--kill'],
	env: gpui_test_env,
	depends: [gpui_test_progs['test-preview']],
	suite: 'libgnomeprintui',
)

foreach num : ['0', '1', '2', '5']
	test('dialog-' + num,
		with_display,
		args: [gpui_test_progs['test-dialog'].full_path(), '--num=' + num],
		env: gpui_test_env,
		depends: [gpui_test_progs['test-dialog']],
		suite: 'libgnomeprintui',
	)
endforeach

test('dialog-8-pdf',
	with_display,
	args: [
		python3.full_path(), '-c',
		'import subprocess, sys, tempfile\n'
		+ 'with tempfile.TemporaryDirectory() as d:\n'
		+ '    sys.exit(subprocess.call([sys.argv[1], "--num=8"], cwd=d))\n',
		gpui_test_progs['test-dialog'].full_path(),
	],
	env: gpui_test_env,
	depends: [gpui_test_progs['test-dialog']],
	suite: 'libgnomeprintui',
)
