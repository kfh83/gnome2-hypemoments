in_folder = find_program('in-folder')

test_bounds = executable('test-gok-bounds',
	['../gok/test-gok-bounds.c', '../gok/gok-bounds.c'],
	include_directories: [top_inc, include_directories('../gok')],
	c_args: gok_cflags,
	dependencies: gok_deps,
)

test('bounds',
	in_folder,
	args: [test_bounds],
	suite: 'gok',
)
