libgames_support_inc = include_directories('.')

libgames_support = static_library('games-support',
	[
		'games-clock.c',
		'games-gconf.c',
		'games-frame.c',
		'games-files.c',
		'games-gridframe.c',
		'games-card-images.c',
		'games-card-pixmaps.c',
		'games-card-selector.c',
		'games-controls.c',
		'games-network.c',
		'games-network-dialog.c',
		'games-preimage.c',
		'games-scores-dialog.c',
	],
	include_directories: [top_inc],
	c_args: [
		'-DDATADIR="@0@"'.format(datadir),
	],
	dependencies: gnome_games_deps,
)

install_data('games-server.py', install_dir: get_option('bindir'), install_mode: 'rwxr-xr-x')
install_data('bonded.png', 'paris.svg', install_dir: datadir / 'pixmaps/gnome-games-common/cards')
install_data('libgnomegames.schemas', install_dir: sysconfdir / 'gconf/schemas')
meson.add_install_script(
	install_schemas,
	gconftool.full_path(),
	sysconfdir,
	sysconfdir / 'gconf/schemas/libgnomegames.schemas',
	skip_if_destdir: true,
)
