foreach name : ['cell-renderer-pixbuf-list', 'debug']
	test(name, executable('test-' + name, 'test-' + name + '.c',
		include_directories: root_inc,
		dependencies: eel_dep,
	), env: test_env)
endforeach
