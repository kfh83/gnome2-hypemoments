tray_marshal = gnome.genmarshal('eggmarshalers', sources: 'eggmarshalers.list', prefix: '_egg_marshal')
applet_programs += {name: executable('notification-area-applet',
	'eggtraymanager.c',
	'fixedtip.c',
	'main.c',
	'obox.c',
	tray_marshal,
	c_args: [standard_args, '-DG_LOG_DOMAIN="notification-area-applet"'],
	include_directories: root_inc,
	dependencies: [applet_dep, x11_dep],
	install: true,
	install_rpath: install_rpath,
	install_dir: libexecdir,
)}
install_data('GNOME_NotificationAreaApplet.xml', install_dir: uidir)
