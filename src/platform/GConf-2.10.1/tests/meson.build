test_args = ['-DG_LOG_DOMAIN="GConf-Tests"']
python = import('python').find_installation()
with_gconfd = files('run-with-gconfd.py')
meson.override_find_program('run-with-gconfd', with_gconfd)

foreach name : ['testaddress', 'testencode', 'testlisteners', 'testunique']
	test(name, executable(name, name + '.c', c_args: test_args, dependencies: gconf_dep))
endforeach

foreach name : ['testchangeset', 'testdirlist', 'testgconf', 'testpersistence', 'testschemas']
	program = executable(name, name + '.c', c_args: test_args, dependencies: gconf_dep)
	test(name, python,
		args: [with_gconfd, gconfd, gconftool, program],
		depends: [xml_backend, oldxml_backend],
		timeout: 120,
	)
endforeach

foreach name : ['testbackend', 'testsave']
	program = executable(name, name + '.c', c_args: test_args, dependencies: gconf_dep)
	foreach backend : ['xml', 'oldxml']
		test(name + '-' + backend, python,
			args: [with_gconfd, gconfd, gconftool, program, backend + ':readwrite:{tmp}/database'],
				depends: [xml_backend, oldxml_backend],
			timeout: 120,
		)
	endforeach
endforeach
