with_display = find_program('with-display')
in_folder = find_program('in-folder')

test_port = executable('test-port',
	['test-port.c', '../src/evolution-webcal-notify.c'],
	include_directories: [top_inc, include_directories('../src')],
	c_args: webcal_cflags,
	dependencies: webcal_deps,
)

test('port',
	with_display,
	args: [in_folder, test_port],
	suite: 'evolution-webcal',
)
