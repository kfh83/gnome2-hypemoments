test_port = executable('test-port',
	'test-port.c',
	c_args: gst_c_args,
	dependencies: libsetuptool_dep,
)

test('port', in_folder,
	args: [test_port],
	suite: 'gnome-system-tools',
)

test_disks_partition = executable('test-disks-partition',
	'test-disks-partition.c',
	'../src/disks/disks-partition.c',
	'../src/disks/disks-mountable.c',
	include_directories: include_directories('../src/disks'),
	c_args: gst_c_args,
	dependencies: libsetuptool_dep,
)

test('disks-partition', in_folder,
	args: [test_disks_partition],
	suite: 'gnome-system-tools',
)
