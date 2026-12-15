gstprops_cflags = [
	'-DGSTPROPS_GLADEDIR="@0@"'.format(datadir / 'gstreamer-properties/glade'),
	'-DGSTPROPS_ICONDIR="@0@"'.format(datadir / 'gstreamer-properties/icons'),
	'-DDATADIR="@0@"'.format(datadir),
	'-DGNOMELOCALEDIR="@0@"'.format(localedir),
	'-DG_LOG_DOMAIN="gstreamer-properties"',
]

executable('gstreamer-properties',
	[
		'gstreamer-properties.c',
		'pipeline-tests.c',
		'pipeline-constants.c',
	],
	include_directories: [top_inc],
	c_args: gstprops_cflags,
	dependencies: [
		gtk_dep,
		gconf_dep,
		libglade_dep,
		libgnome_dep,
		libgnomeui_dep,
		libxml_dep,
		gnome_vfs_dep,
		gst_dep,
	],
	install: true,
	install_rpath: install_rpath,
)

install_data('gstreamer-properties.png', install_dir: datadir / 'gstreamer-properties/icons')
install_data('gstreamer-properties.png', install_dir: datadir / 'pixmaps')
install_data('gstreamer-properties.glade', install_dir: datadir / 'gstreamer-properties/glade')

i18n.merge_file(
	input: 'gstreamer-properties.desktop.in',
	output: 'gstreamer-properties.desktop',
	type: 'desktop',
	po_dir: '../po',
	install: true,
	install_dir: datadir / 'applications',
)

manual_dir = datadir / 'gnome/help/gstreamer-properties/C'
install_data('help/C/gstreamer-properties.xml', 'help/C/legal.xml', install_dir: manual_dir)
install_subdir('help/C/figures', install_dir: manual_dir)
custom_target(
	input: 'help/C/gstreamer-properties-C.omf',
	output: '@PLAINNAME@',
	command: [preinstall, manual_dir / 'gstreamer-properties.xml', '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: datadir / 'omf/gstreamer-properties',
)
