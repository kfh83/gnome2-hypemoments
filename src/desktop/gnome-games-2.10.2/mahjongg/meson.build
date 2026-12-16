executable('mahjongg',
	[
		'mahjongg.c',
		'drawing.c',
		'maps.c',
		'solubility.c',
	],
	link_with: [libgames_support],
	include_directories: [top_inc, libgames_support_inc],
	c_args: [
		'-DDATADIR="@0@"'.format(datadir),
		'-DMAPDIR="@0@"'.format(datadir / 'gnome-games/mahjongg/maps'),
		'-DGNOMELOCALEDIR="@0@"'.format(localedir),
	],
	dependencies: gnome_games_deps,
	install: true,
	install_rpath: install_rpath,
)

install_data('mahjongg.map', install_dir: datadir / 'gnome-games/mahjongg/maps')
install_data('smooth.png', 'postmodern.svg', install_dir: datadir / 'pixmaps/mahjongg')
install_data('gnome-mahjongg.png', install_dir: datadir / 'pixmaps')

i18n.merge_file(
	input: 'mahjongg.desktop.in',
	output: 'mahjongg.desktop',
	type: 'desktop',
	po_dir: '../po',
	install: true,
	install_dir: datadir / 'applications',
)

configure_file(
	input: 'mahjongg.schemas.in',
	output: 'mahjongg.schemas',
	copy: true,
	install: true,
	install_dir: sysconfdir / 'gconf/schemas',
)
meson.add_install_script(
	install_schemas,
	gconftool.full_path(),
	sysconfdir,
	sysconfdir / 'gconf/schemas/mahjongg.schemas',
	skip_if_destdir: true,
)

manual_dir = datadir / 'gnome/help/mahjongg/C'
install_data('help/C/mahjongg.xml', 'help/C/legal.xml', install_dir: manual_dir)
install_subdir('help/C/figures', install_dir: manual_dir)
custom_target(
	input: 'help/C/mahjongg-C.omf',
	output: '@PLAINNAME@',
	command: [preinstall, manual_dir / 'mahjongg.xml', '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: datadir / 'omf/mahjongg',
)
