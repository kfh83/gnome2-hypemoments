executable('blackjack',
	[
		'src/strategy.cpp',
		'src/player.cpp',
		'src/hand.cpp',
		'src/game.cpp',
		'src/blackjack.cpp',
		'src/splash.cpp',
		'src/slot.cpp',
		'src/dialog.cpp',
		'src/events.cpp',
		'src/draw.cpp',
		'src/menu.cpp',
		'src/press_data.cpp',
		'src/card.cpp',
		'src/chips.cpp',
	],
	link_with: [libgames_support],
	include_directories: [top_inc, libgames_support_inc, include_directories('src')],
	cpp_args: [
		'-DPIXMAPDIR="@0@"'.format(datadir / 'pixmaps'),
		'-DDATADIR="@0@"'.format(datadir / 'blackjack'),
		'-DHAVE_GNOME',
		'-DGNOMELOCALEDIR="@0@"'.format(localedir),
	],
	dependencies: gnome_games_deps + [zlib_dep],
	install: true,
	install_rpath: install_rpath,
)

install_data(
	'data/Ameristar.rules',
	'data/Atlantic_City.rules',
	'data/Vegas_Downtown.rules',
	'data/Vegas_Strip.rules',
	install_dir: datadir / 'blackjack',
)
install_data('data/blackjack.desktop', install_dir: datadir / 'applications')

configure_file(
	input: 'data/blackjack.schemas.in',
	output: 'blackjack.schemas',
	copy: true,
	install: true,
	install_dir: sysconfdir / 'gconf/schemas',
)
meson.add_install_script(
	install_schemas,
	gconftool.full_path(),
	sysconfdir,
	sysconfdir / 'gconf/schemas/blackjack.schemas',
	skip_if_destdir: true,
)

install_data(
	'pixmaps/blackjack-splash.png',
	'pixmaps/chip-100.svg',
	'pixmaps/chip-25.svg',
	'pixmaps/chip-5.svg',
	'pixmaps/chip-1.svg',
	'pixmaps/baize.png',
	install_dir: datadir / 'pixmaps/blackjack',
)
install_data('pixmaps/gnome-blackjack.png', install_dir: datadir / 'pixmaps')
install_data('pixmaps/white-outline.svg', install_dir: datadir / 'pixmaps/cards/slots')

manual_dir = datadir / 'gnome/help/blackjack/C'
install_data('help/C/blackjack.xml', 'help/C/legal.xml', install_dir: manual_dir)
install_subdir('help/C/figures', install_dir: manual_dir)
custom_target(
	input: 'help/C/blackjack-C.omf',
	output: '@PLAINNAME@',
	command: [preinstall, manual_dir / 'blackjack.xml', '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: datadir / 'omf/blackjack',
)
