vumeter_cflags = [
	'-DGNOMELOCALEDIR="@0@"'.format(localedir),
	'-DGNOME_ICONDIR="@0@"'.format(datadir / 'pixmaps'),
]

executable('vumeter',
	[
		'gtkled.c',
		'gtkledbar.c',
		'main.c',
	],
	include_directories: [top_inc, include_directories('.')],
	c_args: vumeter_cflags,
	dependencies: [
		glib_dep,
		gthread_dep,
		gtk_dep,
		libgnome_dep,
		libgnomeui_dep,
		pulse_dep,
		pulse_glib_dep,
		pulse_simple_dep,
		m_dep,
	],
	install: true,
	install_rpath: install_rpath,
)

install_data('gnome-vumeter.png', 'gnome-reclevel.png', install_dir: datadir / 'pixmaps')

foreach name : ['vumeter', 'reclevel']
	i18n.merge_file(
		input: '@0@.desktop.in'.format(name),
		output: '@0@.desktop'.format(name),
		type: 'desktop',
		po_dir: '../po',
		install: true,
		install_dir: datadir / 'applications',
	)
endforeach
