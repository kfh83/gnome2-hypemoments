gnometris_defs = [
	'-DDATADIR="@0@"'.format(datadir),
	'-DGNOMELOCALEDIR="@0@"'.format(localedir),
]

executable('gnometris',
	[
		'main.cpp',
		'blocks.cpp',
		'preview.cpp',
		'blockops.cpp',
		'field.cpp',
		'tetris.cpp',
		'scoreframe.cpp',
		'sound.cpp',
		'gnome-canvas-pimage.c',
	],
	link_with: [libgames_support],
	include_directories: [top_inc, libgames_support_inc],
	c_args: gnometris_defs,
	cpp_args: gnometris_defs,
	dependencies: gnome_games_deps,
	install: true,
	install_rpath: install_rpath,
)

install_data('pix/7blocks-tig.png', 'pix/7blocks-gw.png', install_dir: datadir / 'pixmaps/gnometris')
install_data('pix/gnome-gtetris.png', install_dir: datadir / 'pixmaps')
install_data(
	'sounds/gameover.wav',
	'sounds/gnometris.wav',
	'sounds/land.wav',
	'sounds/lines1.wav',
	'sounds/lines2.wav',
	'sounds/lines3.wav',
	'sounds/slide.wav',
	'sounds/turn.wav',
	install_dir: datadir / 'sounds/gnometris',
)

i18n.merge_file(
	input: 'gnometris.desktop.in',
	output: 'gnometris.desktop',
	type: 'desktop',
	po_dir: '../po',
	install: true,
	install_dir: datadir / 'applications',
)

configure_file(
	input: 'gnometris.schemas.in',
	output: 'gnometris.schemas',
	copy: true,
	install: true,
	install_dir: sysconfdir / 'gconf/schemas',
)
meson.add_install_script(
	install_schemas,
	gconftool.full_path(),
	sysconfdir,
	sysconfdir / 'gconf/schemas/gnometris.schemas',
	skip_if_destdir: true,
)

manual_dir = datadir / 'gnome/help/gnometris/C'
install_data('help/C/gnometris.xml', 'help/C/legal.xml', install_dir: manual_dir)
custom_target(
	input: 'help/C/gnometris-C.omf',
	output: '@PLAINNAME@',
	command: [preinstall, manual_dir / 'gnometris.xml', '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: datadir / 'omf/gnometris',
)
