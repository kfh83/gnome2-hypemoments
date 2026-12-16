build_xsltdir = gdu_dep.get_variable('build_xsltdir', default_value: gdu_dep.get_variable('xsltdir'))

test_db2html = configure_file(
	input: '../stylesheets/db2html.xsl.in',
	output: 'test-db2html.xsl',
	configuration: {'DB2HTML': build_xsltdir / 'docbook/html/db2html.xsl'},
)
test_db_title = configure_file(
	input: '../stylesheets/db-title.xsl.in',
	output: 'test-db-title.xsl',
	configuration: {'DB_TITLE': build_xsltdir / 'docbook/common/db-title.xsl'},
)

testdata_dir = meson.current_build_dir() / 'testdata'
testdata_stamp = custom_target('yelp-testdata',
	output: 'testdata.stamp',
	depends: [toc_xml, man_xml],
	command: [
		python, files('stage-testdata.py'),
		'--src-root', meson.project_source_root(),
		'--toc-xml', toc_xml.full_path(),
		'--man-xml', man_xml.full_path(),
		'--db2html-xsl', test_db2html,
		'--db-title-xsl', test_db_title,
		'--out-dir', testdata_dir,
		'--stamp', '@OUTPUT@',
	],
)

unit_env = environment(test_env)
unit_env.set('YELP_DATA_DIR', testdata_dir)
unit_env.set('LANGUAGE', '')

test_io = executable('test-io', 'test-io.c',
	c_args: yelp_c_args,
	dependencies: libyelp_dep,
	build_rpath: mozilla_build_home,
)
test('io', test_io,
	env: unit_env,
	suite: 'yelp',
)

test_uris = executable('test-uris', 'test-uris.c',
	c_args: yelp_c_args,
	dependencies: libyelp_dep,
	build_rpath: mozilla_build_home,
)
test('uris', test_uris,
	env: unit_env,
	depends: testdata_stamp,
	suite: 'yelp',
)

test_parsers = executable('test-parsers', 'test-parsers.c',
	c_args: yelp_c_args,
	dependencies: libyelp_dep,
	build_rpath: mozilla_build_home,
)
test('parsers', test_parsers,
	env: unit_env,
	suite: 'yelp',
)

if not run_gconf.found()
	subdir_done()
endif

gui_env = environment(test_env)
gui_env.set('YELP_DATA_DIR', testdata_dir)
gui_env.set('GNOME_ACCESSIBILITY', '0')
gui_env.set('DBUS_SYSTEM_BUS_ADDRESS', 'unix:path=/nonexistent')
gui_env.set('LANGUAGE', '')
gui_env.set('TEST_GCONFTOOL', gconftool.full_path())
gui_env.set('TEST_SCHEMAS', schemas.full_path())
gui_env.set('LIBGLADE_MODULE_PATH',
	dependency('libgnomeui-2.0').get_variable('glade_modules', default_value: ''),
	dependency('libbonoboui-2.0').get_variable('glade_modules', default_value: ''),
)

foreach name : ['html', 'pagers', 'window']
	prog = executable('test-' + name, 'test-' + name + '.c',
		c_args: yelp_c_args,
		dependencies: libyelp_dep,
		build_rpath: mozilla_build_home,
	)
	test(name, with_display,
		args: [run_gconf.full_path(), gconfd.full_path(), gconftool.full_path(), prog.full_path()],
		env: gui_env,
		depends: [gconfd, gconftool, prog, schemas, testdata_stamp],
		suite: 'yelp',
	)
endforeach

if run_bonobo.found()
	app_env = environment(test_env)
	app_env.set('YELP_DATA_DIR', testdata_dir)
	app_env.set('GNOME_ACCESSIBILITY', '0')
	app_env.set('DBUS_SYSTEM_BUS_ADDRESS', 'unix:path=/nonexistent')
	app_env.set('LANGUAGE', '')
	app_env.set('TEST_GCONFTOOL', gconftool.full_path())
	app_env.set('TEST_SCHEMAS', schemas.full_path())
	app_env.set('BONOBO_ACTIVATION_SERVER', activation_server.full_path())
	app_env.set('BONOBO_ACTIVATION_PATH',
		meson.project_build_root() / 'src',
		bonobo_dep.get_variable('test_servers', default_value: ''),
	)
	app_env.set('LIBGLADE_MODULE_PATH',
		dependency('libgnomeui-2.0').get_variable('glade_modules', default_value: ''),
		dependency('libbonoboui-2.0').get_variable('glade_modules', default_value: ''),
	)
	test('app', with_display,
		args: [
			run_bonobo.full_path(), python.full_path(), '--',
			run_gconf.full_path(), gconfd.full_path(), gconftool.full_path(),
			python.full_path(), meson.current_source_dir() / 'test-app.py', yelp.full_path(),
		],
		env: app_env,
		depends: [activation_server, gconfd, gconftool, yelp, yelp_server, schemas, testdata_stamp],
		suite: 'yelp',
	)
endif
