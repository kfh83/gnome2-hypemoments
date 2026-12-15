e_marshal = gnome.genmarshal('e-marshal',
	sources: 'e-marshal.list',
	prefix: 'e_marshal',
	install_header: true,
	install_dir: includedir / gal_incdir / 'util',
)
e_marshal_c = e_marshal[0]
e_marshal_h = e_marshal[1]

libutil = static_library('util',
	e_marshal_c,
	e_marshal_h,
	iconv_detect_h,
	'e-bit-array.c',
	'e-cache.c',
	'e-iconv.c',
	'e-sorter-array.c',
	'e-sorter.c',
	'e-text-event-processor-emacs-like.c',
	'e-text-event-processor.c',
	'e-util.c',
	'e-xml-utils.c',
	include_directories: root_inc,
	dependencies: gal_deps,
	c_args: [
		'-DG_LOG_DOMAIN="widgets"',
		'-DGNOMELOCALEDIR="@0@"'.format(localedir),
	],
)

install_headers(
	'e-bit-array.h',
	'e-cache.h',
	'e-iconv.h',
	'e-sorter-array.h',
	'e-sorter.h',
	'e-text-event-processor-emacs-like.h',
	'e-text-event-processor-types.h',
	'e-text-event-processor.h',
	'e-util.h',
	'e-xml-utils.h',
	subdir: gal_incdir / 'util',
)
