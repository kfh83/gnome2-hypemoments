with_display = find_program('with-display')
in_folder = find_program('in-folder')

test_port = executable('test-port',
	['test-port.c', '../capplet/vino-url.c', '../server/vino-util.c'],
	link_with: libvncserver,
	include_directories: [top_inc, include_directories('../capplet'), include_directories('../server'), include_directories('../server/libvncserver')],
	dependencies: vino_server_deps,
)

test('port',
	with_display,
	args: [in_folder, test_port],
	suite: 'vino',
)
