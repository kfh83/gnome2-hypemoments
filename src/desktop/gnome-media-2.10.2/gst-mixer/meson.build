mixer_cflags = [
	'-DGNOMELOCALEDIR="@0@"'.format(localedir),
	'-DDATA_DIR="@0@"'.format(datadir / 'gnome-media'),
	'-DPIX_DIR="@0@"'.format(datadir / 'gnome-media/pixmaps'),
]

executable('gnome-volume-control',
	[
		'src/pulse-mixer.c',
		'src/button.c',
		'src/element.c',
		'src/main.c',
		'src/preferences.c',
		'src/track.c',
		'src/volume.c',
		'src/window.c',
	],
	include_directories: [top_inc, include_directories('src')],
	c_args: mixer_cflags,
	dependencies: [
		gtk_dep,
		gconf_dep,
		libgnome_dep,
		libgnomeui_dep,
		pulse_dep,
		pulse_glib_dep,
		m_dep,
	],
	install: true,
	install_rpath: install_rpath,
)

install_data(
	'pixmaps/3dsound.png',
	'pixmaps/chain.png',
	'pixmaps/chain-broken.png',
	'pixmaps/headphones.png',
	'pixmaps/mixer.png',
	'pixmaps/noplay.png',
	'pixmaps/norecord.png',
	'pixmaps/phone.png',
	'pixmaps/play.png',
	'pixmaps/record.png',
	'pixmaps/tone.png',
	'pixmaps/video.png',
	install_dir: datadir / 'gnome-media/pixmaps',
)

install_data('pixmaps/gnome-mixer.png', install_dir: datadir / 'pixmaps')

i18n.merge_file(
	input: 'gnome-volume-control.desktop.in',
	output: 'gnome-volume-control.desktop',
	type: 'desktop',
	po_dir: '../po',
	install: true,
	install_dir: datadir / 'applications',
)

manual_dir = datadir / 'gnome/help/gnome-volume-control/C'
install_data('doc/C/gnome-volume-control.xml', 'doc/C/legal.xml', install_dir: manual_dir)
install_subdir('doc/C/figures', install_dir: manual_dir)
custom_target(
	input: 'doc/C/gnome-volume-control-C.omf',
	output: '@PLAINNAME@',
	command: [preinstall, manual_dir / 'gnome-volume-control.xml', '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: datadir / 'omf/gnome-volume-control',
)
