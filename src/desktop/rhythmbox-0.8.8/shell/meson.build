shell_inc = include_directories('.')

tab_files = []
foreach name : ['AUTHORS', 'MAINTAINERS', 'MAINTAINERS.old', 'DOCUMENTERS']
	tab_files += custom_target(name + '.tab',
		input: '../' + name,
		output: name + '.tab',
		command: [
			python3, '-c',
			'import pathlib, sys; lines = pathlib.Path(sys.argv[1]).read_text().splitlines(); pathlib.Path(sys.argv[2]).write_text(chr(10).join(chr(34) + l.replace(chr(92), chr(92)*2).replace(chr(34), chr(92)+chr(34)) + chr(34) + "," for l in lines) + chr(10))',
			'@INPUT@', '@OUTPUT@',
		],
	)
endforeach

rhythmbox_sources = [
	'main.c',
	'rb-history.c',
	'rb-play-order.c',
	'rb-play-order-linear.c',
	'rb-play-order-linear-loop.c',
	'rb-play-order-random.c',
	'rb-play-order-random-by-age.c',
	'rb-play-order-random-by-age-and-rating.c',
	'rb-play-order-random-by-rating.c',
	'rb-play-order-random-equal-weights.c',
	'rb-play-order-shuffle.c',
	'rb-playlist-manager.c',
	'rb-remote.c',
	'rb-shell.c',
	'rb-shell-clipboard.c',
	'rb-shell-player.c',
	'rb-shell-preferences.c',
	'rb-source-header.c',
	'rb-statusbar.c',
	'rb-tray-icon.c',
	rb_marshal_h,
	rb_idl_h,
] + tab_files

executable('rhythmbox',
	rhythmbox_sources,
	include_directories: [
		top_inc,
		lib_inc,
		metadata_inc,
		player_inc,
		rhythmdb_inc,
		widgets_inc,
		sources_inc,
		corba_inc,
		iradio_inc,
		shell_inc,
	],
	link_with: [
		libsources,
		librbiradio,
		librbwidgets,
		librhythmdb,
		librbplayer,
		librbmetadata,
		librb,
		librbcorba,
	],
	dependencies: rb_deps,
	c_args: common_c_args + ['-DG_LOG_DOMAIN="Rhythmbox"'],
	export_dynamic: true,
	install: true,
	install_rpath: install_rpath,
)
