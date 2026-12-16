with_display = find_program('with-display', 'with_display.py', dirs: [tools_dir])

test_core = executable('test-gthumb-core',
	['test-gthumb-core.c', gthumb_enum_h, gthumb_marshal_h],
	include_directories: [top_inc, libgthumb_inc],
	link_with: [libgthumb],
	dependencies: gthumb_deps,
)

test('gthumb-core', with_display,
	args: [test_core],
	timeout: 30,
)
