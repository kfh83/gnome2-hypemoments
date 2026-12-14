with_display = find_program('with-display', 'xvfb-run', required: false)
if with_display.found()
	draw_themes = executable('draw-themes', 'draw-themes.c', dependencies: gtk_dep)
	test('themes', with_display,
		args: [import('python').find_installation(), files('check_themes.py'), draw_themes, meson.project_source_root() / 'themes', engine_modules],
		timeout: 120,
	)
endif
