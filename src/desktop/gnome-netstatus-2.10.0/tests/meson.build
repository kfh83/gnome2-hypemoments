with_display = find_program('with-display')
in_folder = find_program('in-folder')

test_port = executable('test-port',
	['test-port.c', netstatus_enums[1], netstatus_resources],
	link_with: libnetstatus_core,
	include_directories: [top_inc, include_directories('../src')],
	dependencies: netstatus_deps,
)

test('port',
	with_display,
	args: [in_folder, test_port],
	suite: 'gnome-netstatus',
)
