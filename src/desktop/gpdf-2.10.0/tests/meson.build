with_display = find_program('with-display')
in_folder = find_program('in-folder')

test_port = executable('test-port',
	'test-port.c',
	link_with: [libgpdfshell, libxpdf, libsplash, libfofi, libgoo],
	include_directories: [top_inc, shell_inc, goo_inc, include_directories('../xpdf')],
	dependencies: gpdf_deps,
)

test('port',
	with_display,
	args: [in_folder, test_port],
	suite: 'gpdf',
)
