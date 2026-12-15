executable('test-nautilus-wrap-table', 'test-nautilus-wrap-table.c', 'test.c',
	c_args: '-DNAUTILUS_DATADIR="@0@"'.format(pkgdatadir),
	dependencies: private_dep,
)

in_folder = find_program('in-folder', 'in_folder.py', dirs: tools_dir)
# The sound servers are names that don't exist, so a preview can't reach the session's sound.
test('sound', in_folder,
	args: executable('test-sound', 'test-sound.c', include_directories: root_inc, dependencies: private_dep),
	env: test_env + {
		'PULSE_SERVER': 'unix:/nonexistent/pulse',
		'PIPEWIRE_REMOTE': '/nonexistent/pipewire',
		'JACK_NO_START_SERVER': '1',
		'JACK_DEFAULT_SERVER': 'nonexistent',
	},
)

if not run_gconf.found()
	subdir_done()
endif

foreach name : ['desktop-directory']
	program = executable('test-' + name, 'test-' + name + '.c',
		include_directories: root_inc,
		dependencies: private_dep,
	)
	test(name, run_gconf,
		args: [gconfd.full_path(), gconftool.full_path(), program.full_path()],
		env: test_env,
		depends: [gconfd, gconftool, program],
	)
endforeach

# The bookmark list is part of the program, so the test builds its source.
program = executable('test-bookmark-list', 'test-bookmark-list.c', '../src/nautilus-bookmark-list.c',
	include_directories: [program_inc, include_directories('../src')],
	dependencies: private_dep,
)
test('bookmark-list', run_gconf,
	args: [gconfd.full_path(), gconftool.full_path(), with_display.full_path(), program.full_path()],
	env: test_env,
	depends: [gconfd, gconftool, program],
)

program = executable('test-recent', 'test-recent.c', include_directories: root_inc, dependencies: private_dep)
test('recent', run_gconf,
	args: [gconfd.full_path(), gconftool.full_path(), with_display.full_path(), program.full_path()],
	env: test_env,
	depends: [gconfd, gconftool, program],
)
