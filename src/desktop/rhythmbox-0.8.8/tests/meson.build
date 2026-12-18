test_gst = executable('test-gst',
	['test-gst.c', rb_marshal_h],
	include_directories: [top_inc, lib_inc, metadata_inc, player_inc],
	link_with: [librbplayer, librbmetadata, librb],
	dependencies: rb_deps,
	c_args: common_c_args,
)

test('gst-metadata-player', test_gst,
	env: {'RB_PLAYER_AUDIO_SINK': 'fakesink'},
	timeout: 30,
)

test_playlist = executable('test-playlist',
	['test-playlist.c', rb_marshal_h],
	include_directories: [top_inc, lib_inc],
	link_with: [librb],
	dependencies: rb_deps,
	c_args: common_c_args,
)

test('playlist', test_playlist, timeout: 30)
