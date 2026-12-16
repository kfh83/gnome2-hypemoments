test_open_terminal = executable('test-open-terminal',
	'test-open-terminal.c',
	dependencies: [glib_dep, gtk_dep, nautilus_ext_dep, dependency('gmodule-2.0')],
)

test('open-terminal', with_display,
	args: [test_open_terminal, open_terminal_module.full_path()],
	env: {'LC_ALL': 'C.UTF-8'},
	timeout: 30,
)
