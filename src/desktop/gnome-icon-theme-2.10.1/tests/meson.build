test('folders', python, args: [files('check_folders.py'), index, installed_folders])

test('bridge', python, args: [files('check_bridge.py'), icon_theme_bridge])

with_display = find_program('with-display', 'xvfb-run', required: false)
gtk_dep = dependency('gtk+-2.0', required: false, include_type: 'system')
if with_display.found() and gtk_dep.found()
	find_icons = executable('find-icons', 'find-icons.c', dependencies: gtk_dep)
	test('gtk', with_display, args: [python, files('check_gtk.py'), icon_theme_bridge, find_icons])
endif
