applet_programs += {'gtik': executable('gtik2_applet2',
	'access/accessibledrawingarea.c',
	'access/accessibledrawingareafactory.c',
	'access/customdrawingarea.c',
	'access/factory.c',
	'access/relate.c',
	'gtik.c',
	'quotes.c',
	c_args: '-DGTIK_APPLET_NAME="gtik2_applet"',
	include_directories: [root_inc, include_directories('access')],
	dependencies: [applet_deps, download_dep, gail_dep, json_read_dep],
	install: true,
	install_dir: libexecdir,
	install_rpath: install_rpath,
)}
icon_files += files('gnome-money.png')
schema_files += files('gtik.schemas.in')
server_files += files('GNOME_GtikApplet.server.in.in')
ui_files += files('GNOME_GtikApplet.xml')
manuals += {'gtik2_applet2': 'gtik/help'}
