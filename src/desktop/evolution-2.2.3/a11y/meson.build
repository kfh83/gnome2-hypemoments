a11y_inc = include_directories('.')

libevolution_a11y = shared_library('evolution-a11y',
	[
		'ea-cell-table.c',
	],
	include_directories: [top_inc, a11y_inc],
	dependencies: [atk_dep, glib_dep, gobject_dep, gtk_dep],
	install: true,
	install_dir: privlibdir,
	install_rpath: install_rpath,
)

subdir('widgets')
subdir('addressbook')
subdir('calendar')
