test_modern = executable('test-modern',
	'test-modern.c',
	dependencies: [vte_dep, gtk_dep, glib_dep],
)

test('modern', with_display,
	args: [test_modern],
	env: {
		'LC_ALL': 'C.UTF-8',
		'VTE_TERMCAP_DIR': join_paths(meson.project_build_root(), 'termcaps'),
		'VTE_FONT_DIR': join_paths(meson.project_source_root(), 'fonts'),
	},
	timeout: 30,
)
