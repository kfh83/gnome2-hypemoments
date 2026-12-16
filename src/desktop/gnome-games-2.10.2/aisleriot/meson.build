executable('sol',
	[
		'sol.c',
		'slot.c',
		'dialog.c',
		'cscmi.c',
		'events.c',
		'press_data.c',
		'draw.c',
		'menu.c',
		'card.c',
		'statistics.c',
	],
	link_with: [libgames_support],
	include_directories: [top_inc, libgames_support_inc],
	c_args: [
		'-DDATADIR="@0@"'.format(datadir),
		'-DGLADEDIR="@0@"'.format(datadir / 'sol-games/glade'),
		'-DGNOMELOCALEDIR="@0@"'.format(localedir),
		'-DVERSION="@0@"'.format(meson.project_version()),
	],
	dependencies: gnome_games_deps + [guile_dep],
	install: true,
	install_rpath: install_rpath,
)

install_data('statistics.glade', install_dir: datadir / 'sol-games/glade')
install_data('sol.scm', install_dir: datadir / 'sol-games')
install_subdir('rules', install_dir: datadir / 'sol-games', strip_directory: true)
install_data('baize.png', 'slot.svg', install_dir: datadir / 'pixmaps/cards')
install_data('gnome-aisleriot.png', 'gnome-cardgame.png', install_dir: datadir / 'pixmaps')

foreach d : ['sol', 'freecell']
	i18n.merge_file(
		input: '@0@.desktop.in'.format(d),
		output: '@0@.desktop'.format(d),
		type: 'desktop',
		po_dir: '../po',
		install: true,
		install_dir: datadir / 'applications',
	)
endforeach

configure_file(
	input: 'aisleriot.schemas.in',
	output: 'aisleriot.schemas',
	copy: true,
	install: true,
	install_dir: sysconfdir / 'gconf/schemas',
)
meson.add_install_script(
	install_schemas,
	gconftool.full_path(),
	sysconfdir,
	sysconfdir / 'gconf/schemas/aisleriot.schemas',
	skip_if_destdir: true,
)

foreach lang : ['C', 'fr']
	manual_dir = datadir / 'gnome/help/aisleriot' / lang
	install_subdir('help' / lang,
		install_dir: manual_dir,
		strip_directory: true,
		exclude_files: ['aisleriot-@0@.omf'.format(lang)],
	)
	custom_target(
		input: 'help' / lang / 'aisleriot-@0@.omf'.format(lang),
		output: '@PLAINNAME@',
		command: [preinstall, manual_dir / 'aisleriot.xml', '@INPUT@', '@OUTPUT@'],
		install: true,
		install_dir: datadir / 'omf/aisleriot',
	)
endforeach
