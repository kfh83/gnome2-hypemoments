in_folder = find_program('in-folder')

test_port = executable('test-port',
	'test-port.c',
	lib_gen_headers,
	link_with: [libexchange, libxntlm],
	include_directories: [top_inc, lib_inc, xntlm_inc],
	dependencies: libexchange_deps,
)

test('port', in_folder,
	args: [test_port],
	suite: 'ximian-connector',
)
