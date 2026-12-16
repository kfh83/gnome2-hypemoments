procman_cflags = [
	'-DPROCMAN_DATADIR="@0@"'.format(datadir / 'procman/'),
	'-DDATADIR="@0@"'.format(datadir),
]

executable('gnome-system-monitor',
	[
		'cellrenderer.c',
		'procman.c',
		'interface.c',
		'callbacks.c',
		'load-graph.c',
		'proctable.c',
		'prettytable.c',
		'util.c',
		'infoview.c',
		'procactions.c',
		'procdialogs.c',
		'memmaps.c',
		'openfiles.c',
		'favorites.c',
	],
	include_directories: [top_inc],
	c_args: procman_cflags,
	dependencies: procman_deps,
	install: true,
	install_rpath: install_rpath,
)

merge_xml = find_program('merge-xml')
msgfmt = find_program('msgfmt')
custom_target(
	input: 'gnome-system-monitor.schemas.in',
	output: 'gnome-system-monitor.schemas',
	command: [merge_xml, msgfmt, meson.project_source_root() / 'po', '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: sysconfdir / 'gconf/schemas',
)

meson.add_install_script(
	find_program('install-schemas'),
	find_program('gconftool-2').full_path(),
	sysconfdir,
	sysconfdir / 'gconf/schemas/gnome-system-monitor.schemas',
	skip_if_destdir: true,
)
