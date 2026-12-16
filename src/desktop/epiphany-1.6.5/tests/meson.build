in_folder = find_program('in-folder')

test_port = executable('test-port',
	'test-port.c',
	ephy_lib_type_builtins_h,
	link_with: [libephymisc],
	include_directories: [top_inc, lib_inc],
	dependencies: ephy_deps,
)

test('port', in_folder,
	args: [test_port],
	suite: 'epiphany',
)
