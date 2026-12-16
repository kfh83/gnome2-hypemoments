sources_inc = include_directories('.')

libsources = static_library('sources',
	[
		'rb-source.c',
		'rb-sourcelist.c',
		'rb-sourcelist-model.c',
		'rb-library-source.c',
		'rb-iradio-source.c',
		'rb-playlist-source.c',
		rb_marshal_h,
		rb_idl_h,
	],
	include_directories: [
		top_inc,
		lib_inc,
		corba_inc,
		metadata_inc,
		player_inc,
		rhythmdb_inc,
		widgets_inc,
		iradio_inc,
		sources_inc,
		include_directories('../shell'),
	],
	dependencies: rb_deps,
	c_args: common_c_args + ['-DG_LOG_DOMAIN="Rhythmbox"'],
)
