with_display = find_program('with-display')
in_folder = find_program('in-folder')

test_port = executable('test-port',
	['test-port.c'],
	link_with: [libgames_support],
	include_directories: [top_inc, libgames_support_inc],
	c_args: [
		'-DDATADIR="@0@"'.format(datadir),
		'-DSRCDIR="@0@"'.format(meson.project_source_root()),
	],
	dependencies: gnome_games_deps,
)

test('port',
	with_display,
	args: [in_folder, test_port],
	suite: 'gnome-games',
)

test_guile = executable('test-guile',
	['test-guile.c'],
	include_directories: [top_inc],
	dependencies: [glib_dep, guile_dep],
)

test('guile',
	in_folder,
	args: [test_guile],
	env: {'ASAN_OPTIONS': 'detect_leaks=0'},
	suite: 'gnome-games',
)
