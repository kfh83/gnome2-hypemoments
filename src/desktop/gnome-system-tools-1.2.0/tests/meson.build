test_port = executable('test-port',
	'test-port.c',
	c_args: gst_c_args,
	dependencies: libsetuptool_dep,
)

test('port', in_folder,
	args: [test_port],
	suite: 'gnome-system-tools',
)
