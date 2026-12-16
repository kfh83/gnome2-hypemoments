executable('gtali',
	[
		'gyahtzee.c',
		'clist.c',
		'yahtzee.c',
		'computer.c',
		'setup.c',
	],
	link_with: [libgames_support],
	include_directories: [top_inc, libgames_support_inc],
	c_args: [
		'-DGNOMELOCALEDIR="@0@"'.format(localedir),
		'-DDATADIR="@0@"'.format(datadir),
		'-DGNOMEPIXMAPDIR="@0@"'.format(datadir / 'pixmaps'),
	],
	dependencies: gnome_games_deps,
	install: true,
	install_rpath: install_rpath,
)

install_data('pix/gnome-gtali.png', install_dir: datadir / 'pixmaps')
install_data(
	'pix/gnome-dice-1.svg',
	'pix/gnome-dice-2.svg',
	'pix/gnome-dice-3.svg',
	'pix/gnome-dice-4.svg',
	'pix/gnome-dice-5.svg',
	'pix/gnome-dice-6.svg',
	'pix/gnome-dice-none.svg',
	install_dir: datadir / 'pixmaps/gtali',
)

i18n.merge_file(
	input: 'gtali.desktop.in',
	output: 'gtali.desktop',
	type: 'desktop',
	po_dir: '../po',
	install: true,
	install_dir: datadir / 'applications',
)

configure_file(
	input: 'gtali.schemas.in',
	output: 'gtali.schemas',
	copy: true,
	install: true,
	install_dir: sysconfdir / 'gconf/schemas',
)
meson.add_install_script(
	install_schemas,
	gconftool.full_path(),
	sysconfdir,
	sysconfdir / 'gconf/schemas/gtali.schemas',
	skip_if_destdir: true,
)

foreach lang : ['C', 'da']
	manual_dir = datadir / 'gnome/help/gtali' / lang
	install_data('help' / lang / 'gtali.xml', 'help' / lang / 'legal.xml', install_dir: manual_dir)
	if lang == 'C'
		install_subdir('help/C/figures', install_dir: manual_dir)
	endif
	custom_target(
		input: 'help' / lang / 'gtali-@0@.omf'.format(lang),
		output: '@PLAINNAME@',
		command: [preinstall, manual_dir / 'gtali.xml', '@INPUT@', '@OUTPUT@'],
		install: true,
		install_dir: datadir / 'omf/gtali',
	)
endforeach
