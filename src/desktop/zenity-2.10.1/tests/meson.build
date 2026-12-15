with_display = find_program('with-display')
in_folder = find_program('in-folder')

test_port = executable('test-port',
	'test-port.c',
	link_with: libzenity_core,
	include_directories: [top_inc, include_directories('../src')],
	dependencies: zenity_deps,
)

test('port',
	with_display,
	args: [in_folder, test_port],
	suite: 'zenity',
)
