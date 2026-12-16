iradio_inc = include_directories('.')

librbiradio = static_library('rbiradio',
	[
		'rb-new-station-dialog.c',
		'rb-station-properties-dialog.c',
		rb_marshal_h,
	],
	include_directories: [top_inc, lib_inc, rhythmdb_inc, widgets_inc, iradio_inc],
	dependencies: rb_deps,
	c_args: common_c_args + ['-DG_LOG_DOMAIN="Rhythmbox"'],
)
