with_display = find_program('with-display')
in_folder = find_program('in-folder')

test_port = executable('test-port',
	['test-port.c', '../src/ggv-recent.c'],
	link_with: libgtkgs,
	include_directories: [top_inc, src_inc],
	dependencies: ggv_deps,
)

test('port',
	with_display,
	args: [in_folder, test_port],
	suite: 'ggv',
)
