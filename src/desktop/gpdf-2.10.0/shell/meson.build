shell_cflags = [
	'-DDATADIR="@0@"'.format(datadir),
	'-DGNOMELOCALEDIR="@0@"'.format(localedir),
	'-DGNOMEICONDIR="@0@"'.format(datadir / 'pixmaps'),
]

shell_inc = include_directories('.')

libgpdfshell = static_library('gpdfshell',
	[
		'eel-string.c',
		'eel-vfs-extensions.c',
		'gpdf-uri-input.c',
		'gpdf-recent-facade.c',
		'gpdf-recent-view-toolitem.c',
		'mock-recent-facade.c',
	],
	include_directories: [top_inc],
	c_args: shell_cflags,
	dependencies: gpdf_deps,
)

executable('gpdf',
	'gpdf.c',
	link_with: libgpdfshell,
	include_directories: [top_inc],
	c_args: shell_cflags,
	dependencies: gpdf_deps,
	install: true,
	install_rpath: install_rpath,
)

install_data('gpdf-window-ui.xml', install_dir: datadir / 'gnome-2.0/ui')
