source_dir = meson.project_source_root()
build_dir = meson.project_build_root()

# The themes are drawn when gtk-engines is part of the same build.
engine_themes = []
if gtk_engines_dep.type_name() == 'internal'
	gtk_engines = subproject('gtk-engines')
	engine_themes = gtk_engines.get_variable('engine_themes')
	with_display = gtk_engines.get_variable('with_display')
	if with_display.found()
		test('gtk', with_display,
			args: [python, files('check_gtk.py'), source_dir, build_dir, theme_dir, gtk_engines.get_variable('draw_themes'),
				gtk_engines.get_variable('engine_modules')],
			env: {'PYTHONPATH': gtk_engines.get_variable('engine_test_dir')},
			timeout: 120,
		)
	endif
endif

# GTK looks the icons up when gnome-icon-theme is part of the same build.
if icon_theme_dep.type_name() == 'internal'
	icon_theme = subproject('gnome-icon-theme')
	if icon_theme.get_variable('with_display').found() and icon_theme.get_variable('gtk_dep').found()
		test('modern-names', icon_theme.get_variable('with_display'),
			args: [python, files('check_modern_names.py'), source_dir, icon_theme_dep.get_variable('modern_links'), icon_names,
				icon_theme.get_variable('find_icons')],
		)
	endif
endif
test('files', python, args: [files('check_files.py'), source_dir, build_dir, engine_themes])
