executable('gnect',
	[
		'src/main.c',
		'src/gfx.c',
		'src/prefs.c',
		'src/theme.c',
		'src/adjmtrx.c',
		'src/bintree.c',
		'src/connect4.c',
		'src/evaluate.c',
		'src/heurist.c',
		'src/ia_main.c',
		'src/pbsolver.c',
		'src/playgame.c',
	],
	link_with: [libgames_support],
	include_directories: [top_inc, libgames_support_inc, include_directories('src')],
	c_args: [
		'-DGNOMELOCALEDIR="@0@"'.format(localedir),
		'-DDATADIR="@0@"'.format(datadir),
		'-DGNECT_DATA_DIR="@0@/"'.format(datadir),
	],
	dependencies: gnome_games_deps,
	install: true,
	install_rpath: install_rpath,
)

install_data('data/white_ob.cn4', install_dir: datadir / 'gnect')
install_data('data/gnect.desktop', install_dir: datadir / 'applications')

configure_file(
	input: 'data/gnect.schemas.in',
	output: 'gnect.schemas',
	copy: true,
	install: true,
	install_dir: sysconfdir / 'gconf/schemas',
)
meson.add_install_script(
	install_schemas,
	gconftool.full_path(),
	sysconfdir,
	sysconfdir / 'gconf/schemas/gnect.schemas',
	skip_if_destdir: true,
)

install_data(
	'pixmaps/tileset_50x50_classic.png',
	'pixmaps/tileset_50x50_catseyes.png',
	'pixmaps/tileset_50x50_square.png',
	'pixmaps/tileset_50x50_glassy.png',
	'pixmaps/tileset_50x50_hcontrast.png',
	'pixmaps/bg_grotty.jpg',
	'pixmaps/bg_nightfall.jpg',
	'pixmaps/bg_toplight.png',
	install_dir: datadir / 'pixmaps/gnect',
)
install_data('pixmaps/gnect-icon.png', install_dir: datadir / 'pixmaps')

manual_dir = datadir / 'gnome/help/gnect/C'
install_data('help/C/gnect.xml', 'help/C/legal.xml', install_dir: manual_dir)
install_subdir('help/C/figures', install_dir: manual_dir)
custom_target(
	input: 'help/C/gnect-C.omf',
	output: '@PLAINNAME@',
	command: [preinstall, manual_dir / 'gnect.xml', '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: datadir / 'omf/gnect',
)
