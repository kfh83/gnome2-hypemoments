executable('iagno',
	[
		'gnothello.c',
		'network.c',
		'othello.c',
		'properties.c',
	],
	link_with: [libgames_support],
	include_directories: [top_inc, libgames_support_inc],
	c_args: [
		'-DDATADIR="@0@"'.format(datadir),
		'-DGNOMELOCALEDIR="@0@"'.format(localedir),
	],
	dependencies: gnome_games_deps,
	install: true,
	install_rpath: install_rpath,
)

install_data('classic.png', 'woodtrim.png', install_dir: datadir / 'pixmaps/iagno')
install_data('iagno.png', install_dir: datadir / 'pixmaps')
install_data('sounds/flip-piece.wav', 'sounds/gameover.wav', install_dir: datadir / 'sounds/iagno')

i18n.merge_file(
	input: 'iagno.desktop.in',
	output: 'iagno.desktop',
	type: 'desktop',
	po_dir: '../po',
	install: true,
	install_dir: datadir / 'applications',
)

i18n.merge_file(
	input: 'iagno.soundlist.in',
	output: 'iagno.soundlist',
	type: 'desktop',
	po_dir: '../po',
	install: true,
	install_dir: sysconfdir / 'sound/events',
)

configure_file(
	input: 'iagno.schemas.in',
	output: 'iagno.schemas',
	copy: true,
	install: true,
	install_dir: sysconfdir / 'gconf/schemas',
)
meson.add_install_script(
	install_schemas,
	gconftool.full_path(),
	sysconfdir,
	sysconfdir / 'gconf/schemas/iagno.schemas',
	skip_if_destdir: true,
)

manual_dir = datadir / 'gnome/help/iagno/C'
install_data('help/C/iagno.xml', 'help/C/legal.xml', install_dir: manual_dir)
install_subdir('help/C/figures', install_dir: manual_dir)
custom_target(
	input: 'help/C/iagno-C.omf',
	output: '@PLAINNAME@',
	command: [preinstall, manual_dir / 'iagno.xml', '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: datadir / 'omf/iagno',
)
