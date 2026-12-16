tray_marshal = gnome.genmarshal('eggmarshalers', sources: 'eggmarshalers.list', prefix: '_egg_marshal')
sni_sources = files('sni-dbusmenu.c', 'sni-manager.c', 'sni-watcher.c')
applet_programs += {name: executable('notification-area-applet',
	'eggtraymanager.c',
	'fixedtip.c',
	'main.c',
	'obox.c',
	sni_sources,
	tray_marshal,
	c_args: [standard_args, '-DG_LOG_DOMAIN="notification-area-applet"'],
	include_directories: root_inc,
	dependencies: [applet_dep, gio_dep, x11_dep],
	install: true,
	install_rpath: install_rpath,
	install_dir: libexecdir,
)}
install_data('GNOME_NotificationAreaApplet.xml', install_dir: uidir)
