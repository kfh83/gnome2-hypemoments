ggv_corba = custom_target('ggv-corba',
	input: '../idl/Ggv.idl',
	output: [
		'Ggv.h',
		'Ggv-common.c',
		'Ggv-stubs.c',
		'Ggv-skels.c',
	],
	command: [
		orbit_idl,
		'-I', libbonobo_idl,
		'-I', bonobo_activation_idl,
		'--output-dir=@OUTDIR@',
		'@INPUT@',
	],
)

ggv_cflags = [
	'-DG_LOG_DOMAIN="GGV"',
	'-DGNOMELOCALEDIR="@0@"'.format(localedir),
	'-DGNOMEICONDIR="@0@"'.format(datadir / 'pixmaps'),
	'-DDATADIR="@0@"'.format(datadir),
]

src_inc = include_directories('.')

libgtkgs = static_library('gtkgs',
	[
		ggv_corba,
		'gtkgs.c',
		'ps.c',
		'ggvutils.c',
		'gsdefaults.c',
		'gsio.c',
		'ggv-msg-window.c',
		'ggv-prefs.c',
		'ggv-prefs-ui.c',
		'gtkchecklist.c',
		'cursors.c',
	],
	include_directories: [top_inc],
	c_args: ggv_cflags,
	dependencies: ggv_deps,
)

executable('ggv',
	[
		ggv_corba[0],
		'ggv-window.c',
		'ggv-recent.c',
		'main.c',
	],
	link_with: libgtkgs,
	include_directories: [top_inc],
	c_args: ggv_cflags,
	dependencies: ggv_deps,
	install: true,
	install_rpath: install_rpath,
)

install_data('ggv-ui.xml', install_dir: datadir / 'gnome-2.0/ui')

install_data(
	'stock/clearall.xpm',
	'stock/toggleall.xpm',
	'stock/toggleeven.xpm',
	'stock/toggleodd.xpm',
	'stock/zoom.xpm',
	'stock/fitwidth.png',
	install_dir: datadir / 'pixmaps/ggv',
)
