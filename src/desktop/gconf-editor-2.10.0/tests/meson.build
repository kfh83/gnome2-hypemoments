test_port = executable(
	'test-port',
	'test-port.c',
	gconf_marshal[1],
	include_directories: [root_inc, src_inc],
	c_args: gce_c_args,
	link_with: libgce,
	dependencies: gce_deps,
)

with_display = find_program('with-display', 'with_display.py', dirs: tools_dir)
in_folder = find_program('in-folder', 'in_folder.py', dirs: tools_dir)
run_gconfd = find_program('run-with-gconfd', required: false)
gconfd = find_program('gconfd-2', required: false)

if run_gconfd.found() and gconfd.found()
	test(
		'port',
		run_gconfd,
		args: [gconfd, gconftool, with_display, in_folder, test_port],
		suite: 'gconf-editor',
	)
endif
