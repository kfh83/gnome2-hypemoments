gvm_cflags = [
	'-DGNOMELOCALEDIR="@0@"'.format(localedir),
	'-DBINDIR="@0@"'.format(bindir),
	'-DGLADEDIR="@0@"'.format(pkgdatadir),
	'-DDATADIR="@0@"'.format(datadir),
]

gvm_deps = [
	glib_dep,
	gio_dep,
	gtk_dep,
	gconf_dep,
	libgnome_dep,
	libgnomeui_dep,
	x11_dep,
]

capp_deps = [
	glib_dep,
	gio_dep,
	gtk_dep,
	libglade_dep,
	gconf_dep,
	libgnome_dep,
	libgnomeui_dep,
]

executable('gnome-volume-manager',
	[
		'manager.c',
		'clipboard.c',
	],
	include_directories: [top_inc],
	c_args: gvm_cflags,
	dependencies: gvm_deps,
	install: true,
	install_rpath: install_rpath,
)

executable('gnome-volume-properties',
	['properties.c'],
	include_directories: [top_inc],
	c_args: gvm_cflags,
	dependencies: capp_deps,
	install: true,
	install_rpath: install_rpath,
)
