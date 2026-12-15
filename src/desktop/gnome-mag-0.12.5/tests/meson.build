in_folder = find_program('in-folder')

test_port = executable('test-port',
	['test-port.c', mag_corba[0]],
	link_with: [libgnome_mag],
	include_directories: [top_inc],
	dependencies: lib_deps,
)

test('port',
	in_folder,
	args: [test_port],
	suite: 'gnome-mag',
)
