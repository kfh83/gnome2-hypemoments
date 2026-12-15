with_display = find_program('with-display')
in_folder = find_program('in-folder')

test_port = executable('test-port',
	'test-port.c',
	include_directories: [top_inc],
	dependencies: [libnautilus_burn_dep],
)

test('port',
	with_display,
	args: [in_folder, test_port],
	suite: 'nautilus-cd-burner',
)
