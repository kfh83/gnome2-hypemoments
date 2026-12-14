with_display = find_program('with-display', 'xvfb-run', required: false)
if with_display.found()
	python = import('python').find_installation()
	draw_themes = executable('draw-themes', 'draw-themes.c', dependencies: gtk_dep)
	engine_test_dir = meson.current_source_dir()
	test('themes', with_display,
		args: [python, files('check_themes.py'), draw_themes, engine_themes, engine_modules],
		timeout: 120,
	)
endif
