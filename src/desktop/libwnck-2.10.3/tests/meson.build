with_display = find_program('with-display', 'xvfb-run')

# Alone, xvfb-run has to look for a free display, and two of them can find the same one.
alone = not meson.is_subproject()

desktop = static_library('desktop', 'desktop.c', dependencies: [libwnck_dep, x11_dep])
foreach name : ['pager', 'screen', 'selector', 'tasklist', 'window']
	program = executable('test-' + name, name + '.c',
		link_with: desktop,
		dependencies: [libwnck_dep, x11_dep, dependency('xrender')],
	)
	test(name, with_display, args: alone ? ['-a', program] : [program],
		env: {'LC_ALL': 'C.UTF-8', 'LANGUAGE': '', 'GTK2_RC_FILES': ''},
		is_parallel: not alone,
	)
endforeach
