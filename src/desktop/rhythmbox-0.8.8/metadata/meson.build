metadata_inc = include_directories('.')

librbmetadata = static_library('rbmetadata',
	[
		'rb-metadata-common.c',
		'rb-metadata-gst.c',
	],
	include_directories: [top_inc, lib_inc, metadata_inc],
	dependencies: rb_deps,
	c_args: common_c_args + ['-DG_LOG_DOMAIN="Rhythmbox"'],
)
