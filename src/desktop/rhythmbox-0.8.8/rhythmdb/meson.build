rhythmdb_inc = include_directories('.')

librhythmdb = static_library('rhythmdb',
	[
		'rhythmdb.c',
		'rhythmdb-property-model.c',
		'rhythmdb-query-model.c',
		'rhythmdb-tree.c',
		rb_marshal_h,
	],
	include_directories: [top_inc, lib_inc, metadata_inc, rhythmdb_inc],
	dependencies: rb_deps,
	c_args: common_c_args + ['-DG_LOG_DOMAIN="RhythmDB"'],
)
