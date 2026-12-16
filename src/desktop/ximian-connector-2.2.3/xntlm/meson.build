xntlm_inc = include_directories('.')

libxntlm = static_library('xntlm',
	[
		'xntlm.c',
		'xntlm-des.c',
		'xntlm-md4.c',
	],
	include_directories: [top_inc],
	dependencies: [glib_dep],
)
