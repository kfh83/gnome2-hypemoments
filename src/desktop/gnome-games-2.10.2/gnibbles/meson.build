executable('gnibbles',
	[
		'bonus.c',
		'boni.c',
		'warp.c',
		'warpmanager.c',
		'worm.c',
		'gnibbles.c',
		'network.c',
		'properties.c',
		'preferences.c',
		'scoreboard.c',
		'main.c',
	],
	link_with: [libgames_support],
	include_directories: [top_inc, libgames_support_inc],
	c_args: [
		'-DGNOMELOCALEDIR="@0@"'.format(localedir),
		'-DREAL_DATADIR="@0@"'.format(datadir),
	],
	dependencies: gnome_games_deps,
	install: true,
	install_rpath: install_rpath,
)

install_data('gnome-nibbles.png', install_dir: datadir / 'pixmaps')
install_data('gnibbles.png', 'gnibbles-logo.png', install_dir: datadir / 'pixmaps/gnibbles')
install_subdir('pix', install_dir: datadir / 'pixmaps/gnibbles', strip_directory: true)

levels = []
foreach i : range(1, 27)
	levels += 'level@0@.gnl'.format(i < 10 ? '00@0@'.format(i) : '0@0@'.format(i))
endforeach
install_data(levels, install_dir: datadir / 'gnibbles')

install_data(
	'sounds/appear.wav',
	'sounds/bonus.wav',
	'sounds/crash.wav',
	'sounds/gobble.wav',
	'sounds/laughter.wav',
	'sounds/life.wav',
	'sounds/pop.wav',
	'sounds/reverse.wav',
	'sounds/teleport.wav',
	install_dir: datadir / 'sounds/gnibbles',
)

i18n.merge_file(
	input: 'gnibbles.desktop.in',
	output: 'gnibbles.desktop',
	type: 'desktop',
	po_dir: '../po',
	install: true,
	install_dir: datadir / 'applications',
)

i18n.merge_file(
	input: 'gnibbles.soundlist.in',
	output: 'gnibbles.soundlist',
	type: 'desktop',
	po_dir: '../po',
	install: true,
	install_dir: sysconfdir / 'sound/events',
)

configure_file(
	input: 'gnibbles.schemas.in',
	output: 'gnibbles.schemas',
	copy: true,
	install: true,
	install_dir: sysconfdir / 'gconf/schemas',
)
meson.add_install_script(
	install_schemas,
	gconftool.full_path(),
	sysconfdir,
	sysconfdir / 'gconf/schemas/gnibbles.schemas',
	skip_if_destdir: true,
)

manual_dir = datadir / 'gnome/help/gnibbles/C'
install_data('help/C/gnibbles.xml', 'help/C/legal.xml', install_dir: manual_dir)
install_subdir('help/C/figures', install_dir: manual_dir)
custom_target(
	input: 'help/C/gnibbles-C.omf',
	output: '@PLAINNAME@',
	command: [preinstall, manual_dir / 'gnibbles.xml', '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: datadir / 'omf/gnibbles',
)
