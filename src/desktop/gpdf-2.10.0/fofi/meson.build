fofi_inc = include_directories('.')

libfofi = static_library('fofi',
	[
		'FoFiBase.cc',
		'FoFiEncodings.cc',
		'FoFiTrueType.cc',
		'FoFiType1.cc',
		'FoFiType1C.cc',
	],
	include_directories: [top_inc, goo_inc],
)
