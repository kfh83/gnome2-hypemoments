in_folder = find_program('in-folder')

test_port = executable('test-port',
	['test-port.c'],
	link_with: [libsrutil],
	include_directories: [top_inc, srutil_inc],
	dependencies: [glib_dep, gtk_dep, gconf_dep],
)

test('port',
	in_folder,
	args: [test_port],
	suite: 'gnopernicus',
)
