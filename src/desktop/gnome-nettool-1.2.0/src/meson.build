dialogdir = datadir / 'gnome-nettool/dialogs'

nettool_cflags = [
	'-DGNOME_NETTOOL_LOCALEDIR="@0@"'.format(localedir),
	'-DDATADIR="@0@"'.format(dialogdir + '/'),
	'-DPIXMAPS_DIR="@0@"'.format(datadir / 'gnome-nettool/pixmaps'),
]

executable('gnome-nettool',
	[
		'callbacks.c',
		'nettool.c',
		'gn-combo-history.c',
		'ping.c',
		'traceroute.c',
		'netstat.c',
		'info.c',
		'scan.c',
		'lookup.c',
		'finger.c',
		'whois.c',
		'utils.c',
		'util-mii.c',
		'main.c',
	],
	include_directories: [top_inc],
	c_args: nettool_cflags,
	dependencies: nettool_deps,
	export_dynamic: true,
	install: true,
	install_rpath: install_rpath,
)

install_data('gnome-nettool.glade', install_dir: dialogdir)

i18n.merge_file(
	input: 'gnome-nettool.desktop.in',
	output: 'gnome-nettool.desktop',
	type: 'desktop',
	po_dir: '../po',
	install: true,
	install_dir: datadir / 'applications',
)
