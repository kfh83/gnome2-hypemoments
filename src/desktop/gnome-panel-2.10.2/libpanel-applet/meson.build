applet_args = [
	'-DPANEL_APPLET_DATADIR="@0@"'.format(datadir),
	'-DPANEL_APPLET_GLADEDIR="@0@"'.format(gladedir),
]

install_headers('panel-applet-gconf.h', 'panel-applet.h', install_dir: includedir / 'panel-2.0')
applet_enums = gnome.mkenums('panel-applet-enums',
	sources: 'panel-applet.h',
	h_template: 'panel-applet-enums.h.in',
	c_template: 'panel-applet-enums.c.in',
	install_header: true,
	install_dir: includedir / 'panel-2.0',
)
applet_marshal = gnome.genmarshal('panel-applet-marshal', sources: 'panel-applet-marshal.list', prefix: 'panel_applet_marshal')

libpanel_applet = shared_library('panel-applet-2',
	'panel-applet-gconf.c',
	'panel-applet-shell.c',
	'panel-applet.c',
	applet_enums,
	applet_marshal,
	panel_idl,
	c_args: applet_args,
	include_directories: [root_inc, idl_inc],
	dependencies: [glib_dep, gtk_dep, orbit_dep, gconf_dep, bonoboui_dep, gnomeui_dep, x11_dep],
	version: '0.1.5',
	install: true,
	install_rpath: install_rpath,
)
applet_dep = declare_dependency(
	sources: [applet_enums[1], panel_idl[0]],
	include_directories: ['.', idl_inc],
	link_with: libpanel_applet,
	dependencies: [glib_dep, gtk_dep, orbit_dep, gconf_dep, bonoboui_dep, gnomeui_dep],
	version: meson.project_version(),
)
meson.override_dependency('libpanelapplet-2.0', applet_dep)

configure_file(
	input: 'libpanelapplet-2.0.pc.in',
	output: 'libpanelapplet-2.0.pc',
	configuration: {
		'prefix': prefix,
		'exec_prefix': prefix,
		'libdir': libdir,
		'includedir': includedir,
		'VERSION': meson.project_version(),
	},
	install_dir: libdir / 'pkgconfig',
)

executable('panel-test-applets', 'panel-test-applets.c',
	c_args: applet_args,
	include_directories: root_inc,
	dependencies: [applet_dep, libglade_dep],
	export_dynamic: true,
	install: true,
	install_rpath: install_rpath,
)
install_data('panel-test-applets.glade', install_dir: gladedir)

# A sample applet that isn't installed
executable('test-bonobo-applet', 'test-bonobo-applet.c',
	include_directories: root_inc,
	dependencies: applet_dep,
)
