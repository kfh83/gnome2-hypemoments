webcal_deps = [
	glib_dep,
	gtk_dep,
	libgnomeui_dep,
	libecal_dep,
	libsoup_dep,
]

webcal_cflags = [
	'-DGNOMELOCALEDIR="@0@"'.format(localedir),
]

executable('evolution-webcal',
	[
		'evolution-webcal-main.c',
		'evolution-webcal-notify.c',
	],
	include_directories: [top_inc],
	c_args: webcal_cflags,
	dependencies: webcal_deps,
	install: true,
	install_dir: libexecdir,
	install_rpath: install_rpath,
)
