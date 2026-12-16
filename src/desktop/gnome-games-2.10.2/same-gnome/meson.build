executable('same-gnome',
	[
		'drawing.c',
		'game.c',
		'input.c',
		'same-gnome.c',
		'ui.c',
	],
	link_with: [libgames_support],
	include_directories: [top_inc, libgames_support_inc],
	c_args: [
		'-DGNOMELOCALEDIR="@0@"'.format(localedir),
		'-DDATADIR="@0@"'.format(datadir),
		'-DTHEMEDIR="@0@"'.format(datadir / 'gnome-games/same-gnome/themes/2.10'),
	],
	dependencies: gnome_games_deps,
	install: true,
	install_rpath: install_rpath,
)

install_data('planets.png', 'stones.png', install_dir: datadir / 'gnome-games/same-gnome/themes/2.10')
install_data('gnome-gsame.png', install_dir: datadir / 'pixmaps')

i18n.merge_file(
	input: 'same-gnome.desktop.in',
	output: 'same-gnome.desktop',
	type: 'desktop',
	po_dir: '../po',
	install: true,
	install_dir: datadir / 'applications',
)

configure_file(
	input: 'same-gnome.schemas.in',
	output: 'same-gnome.schemas',
	copy: true,
	install: true,
	install_dir: sysconfdir / 'gconf/schemas',
)
meson.add_install_script(
	install_schemas,
	gconftool.full_path(),
	sysconfdir,
	sysconfdir / 'gconf/schemas/same-gnome.schemas',
	skip_if_destdir: true,
)

manual_dir = datadir / 'gnome/help/same-gnome/C'
install_data('help/C/same-gnome.xml', 'help/C/legal.xml', install_dir: manual_dir)
install_subdir('help/C/figures', install_dir: manual_dir)
custom_target(
	input: 'help/C/same-gnome-C.omf',
	output: '@PLAINNAME@',
	command: [preinstall, manual_dir / 'same-gnome.xml', '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: datadir / 'omf/same-gnome',
)
