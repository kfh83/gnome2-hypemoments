executable('gnomine',
	[
		'gnomine.c',
		'minefield.c',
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

install_data(
	'face-cool.png',
	'face-sad.png',
	'face-smile.png',
	'face-win.png',
	'face-worried.png',
	'flag.svg',
	'flag-question.svg',
	'mine.svg',
	install_dir: datadir / 'pixmaps/gnomine',
)
install_data('gnome-gnomine.png', install_dir: datadir / 'pixmaps')

i18n.merge_file(
	input: 'gnomine.desktop.in',
	output: 'gnomine.desktop',
	type: 'desktop',
	po_dir: '../po',
	install: true,
	install_dir: datadir / 'applications',
)

configure_file(
	input: 'gnomine.schemas.in',
	output: 'gnomine.schemas',
	copy: true,
	install: true,
	install_dir: sysconfdir / 'gconf/schemas',
)
meson.add_install_script(
	install_schemas,
	gconftool.full_path(),
	sysconfdir,
	sysconfdir / 'gconf/schemas/gnomine.schemas',
	skip_if_destdir: true,
)

manual_dir = datadir / 'gnome/help/gnomine/C'
install_data('help/C/gnomine.xml', 'help/C/legal.xml', install_dir: manual_dir)
install_subdir('help/C/figures', install_dir: manual_dir)
custom_target(
	input: 'help/C/gnomine-C.omf',
	output: '@PLAINNAME@',
	command: [preinstall, manual_dir / 'gnomine.xml', '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: datadir / 'omf/gnomine',
)
