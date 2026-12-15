jpegutils_inc = include_directories('.')

libeog_jpegutils = static_library(
	'eog-jpegutils',
	'transupp.c',
	include_directories: [root_inc, jpegutils_inc],
	dependencies: [libjpeg_dep, libexif_dep],
)
