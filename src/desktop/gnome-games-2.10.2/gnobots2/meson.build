executable('gnobots2',
	[
		'gnobots.c',
		'statusbar.c',
		'gameconfig.c',
		'menu.c',
		'properties.c',
		'graphics.c',
		'keyboard.c',
		'game.c',
		'sound.c',
		'cursors.c',
	],
	link_with: [libgames_support],
	include_directories: [top_inc, libgames_support_inc],
	c_args: [
		'-DGNOMELOCALEDIR="@0@"'.format(localedir),
		'-DDATADIR="@0@"'.format(datadir),
	],
	dependencies: gnome_games_deps,
	install: true,
	install_rpath: install_rpath,
)

install_data('gnome-gnobots2.png', 'teleport.png', 'rteleport.png', install_dir: datadir / 'pixmaps')
install_data('gnomes.png', 'robots.png', 'yahoo.png', 'aieee.png', 'splat.png', install_dir: datadir / 'pixmaps/gnobots2')
install_data(
	'robots2.cfg',
	'robots2_easy.cfg',
	'classic_robots.cfg',
	'robots_with_safe_teleport.cfg',
	'nightmare.cfg',
	install_dir: datadir / 'gnobots2',
)
install_data(
	'bad.wav',
	'die.wav',
	'splat.wav',
	'teleport.wav',
	'victory.wav',
	'yahoo.wav',
	install_dir: datadir / 'sounds/gnobots2',
)

i18n.merge_file(
	input: 'gnobots2.desktop.in',
	output: 'gnobots2.desktop',
	type: 'desktop',
	po_dir: '../po',
	install: true,
	install_dir: datadir / 'applications',
)

i18n.merge_file(
	input: 'gnobots2.soundlist.in',
	output: 'gnobots2.soundlist',
	type: 'desktop',
	po_dir: '../po',
	install: true,
	install_dir: sysconfdir / 'sound/events',
)

configure_file(
	input: 'gnobots2.schemas.in',
	output: 'gnobots2.schemas',
	copy: true,
	install: true,
	install_dir: sysconfdir / 'gconf/schemas',
)
meson.add_install_script(
	install_schemas,
	gconftool.full_path(),
	sysconfdir,
	sysconfdir / 'gconf/schemas/gnobots2.schemas',
	skip_if_destdir: true,
)

foreach lang : ['C', 'da', 'es', 'it']
	manual_dir = datadir / 'gnome/help/gnobots2' / lang
	install_data('help' / lang / 'gnobots2.xml', 'help' / lang / 'legal.xml', install_dir: manual_dir)
	if lang == 'C'
		install_subdir('help/C/figures', install_dir: manual_dir)
	endif
	custom_target(
		input: 'help' / lang / 'gnobots2-@0@.omf'.format(lang),
		output: '@PLAINNAME@',
		command: [preinstall, manual_dir / 'gnobots2.xml', '@INPUT@', '@OUTPUT@'],
		install: true,
		install_dir: datadir / 'omf/gnobots2',
	)
endforeach
