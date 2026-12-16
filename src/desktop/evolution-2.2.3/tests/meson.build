test_port = executable('test-port',
	'test-port.c',
	link_with: [libeutil],
	include_directories: [top_inc],
	dependencies: [glib_dep, gobject_dep, libxml_dep],
)

test('port', in_folder,
	args: [test_port],
	suite: 'evolution',
)
