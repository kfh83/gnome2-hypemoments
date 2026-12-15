with_display = find_program('with-display')
in_folder = find_program('in-folder')

test_port = executable('test-port',
	['test-port.c', '../src/clipboard.c'],
	include_directories: [top_inc, include_directories('../src')],
	c_args: gvm_cflags,
	dependencies: gvm_deps,
)

test('port',
	with_display,
	args: [in_folder, test_port],
	suite: 'gnome-volume-manager',
)
