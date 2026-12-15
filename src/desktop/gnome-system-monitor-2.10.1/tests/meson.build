with_display = find_program('with-display')
in_folder = find_program('in-folder')

test_port = executable('test-port',
	['test-port.c', '../src/cellrenderer.c', '../src/util.c'],
	include_directories: [top_inc, include_directories('../src')],
	dependencies: procman_deps,
)

test('port',
	with_display,
	args: [in_folder, test_port],
	suite: 'gnome-system-monitor',
)
