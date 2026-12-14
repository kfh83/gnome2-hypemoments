applet_programs += {name: executable('fish-applet-2', 'fish.c',
	c_args: ['-DFISH_ICONDIR="@0@"'.format(pixmapdir), '-DFISH_GLADEDIR="@0@"'.format(gladedir)],
	include_directories: root_inc,
	dependencies: [applet_dep, libglade_dep],
	install: true,
	install_rpath: install_rpath,
	install_dir: libexecdir,
)}
install_data('fish.glade', install_dir: gladedir)
install_data('fishanim.png', 'footguy.png', 'monkey.png', 'oldwanda.png', install_dir: pixmapdir)
install_data('gnome-fish.png', install_dir: icondir)
install_data('GNOME_FishApplet.xml', install_dir: uidir)
