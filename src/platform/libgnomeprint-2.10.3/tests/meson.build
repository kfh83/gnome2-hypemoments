subdir('tools')

gp_test_progs = {}
foreach name : ['generate', 'gpa-test', 'fonts', 'simple', 'pango']
	gp_test_progs += {
		name: executable(name,
			name + '.c',
			include_directories: [top_inc, include_directories('../libgnomeprint/gpa')],
			link_with: libgnomeprint,
			dependencies: gp_deps + [popt_dep],
		)
	}
endforeach

test_libgnomeprint = executable('test-libgnomeprint',
	'test-libgnomeprint.c',
	include_directories: [top_inc, include_directories('../libgnomeprint/gpa'), include_directories('../libgnomeprint/ttsubset')],
	link_with: libgnomeprint,
	dependencies: gp_deps,
)

test_cups = executable('test-cups',
	'test-cups.c',
	c_args: ['-DG_LOG_DOMAIN="GnomePrintCupsTest"'],
	include_directories: [top_inc, include_directories('../libgnomeprint/gpa')],
	link_with: libgnomeprint,
	dependencies: gp_deps + [cups_dep],
)

gp_test_env = environment()
gp_test_env.set('GNOME_PRINT_DATA_DIR', gp_build_datadir)
gp_test_env.set('GNOME_PRINT_MODULES_DIR', gp_build_modulesdir)
gp_test_env.set('CUPS_SERVER', '/nonexistent')

test('unit',
	test_libgnomeprint,
	env: gp_test_env,
	depends: [globals_xml, gp_staged_modules],
	suite: 'libgnomeprint',
)

test('cups',
	test_cups,
	env: gp_test_env,
	depends: [globals_xml, gp_staged_modules],
	suite: 'libgnomeprint',
)

test('tools',
	python3,
	args: [
		files('run-tools-tests.py'),
		gp_test_progs['generate'].full_path(),
		pdfcheck.full_path(),
		gp_test_progs['fonts'].full_path(),
		gp_test_progs['pango'].full_path(),
		gp_test_progs['gpa-test'].full_path(),
		meson.current_source_dir() / 'files',
	],
	env: gp_test_env,
	depends: [
		globals_xml,
		gp_staged_modules,
		gp_test_progs['generate'],
		pdfcheck,
		gp_test_progs['fonts'],
		gp_test_progs['pango'],
		gp_test_progs['gpa-test'],
	],
	suite: 'libgnomeprint',
)
