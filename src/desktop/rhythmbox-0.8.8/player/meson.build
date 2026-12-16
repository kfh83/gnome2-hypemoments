player_inc = include_directories('.')

librbplayer = static_library('rbplayer',
	[
		'rb-player-gst.c',
		rb_marshal_h,
	],
	include_directories: [top_inc, lib_inc, metadata_inc, player_inc],
	dependencies: rb_deps,
	c_args: common_c_args + ['-DG_LOG_DOMAIN="Rhythmbox"'],
)
