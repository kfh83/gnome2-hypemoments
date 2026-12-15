libeog_inc = include_directories('.')

libeog_marshal = gnome.genmarshal(
	'libeog-marshal',
	sources: 'libeog-marshal.list',
	prefix: 'libeog_marshal',
)

libeog_sources = [
	'access.c',
	'accessible-image-view-factory.c',
	'accessible-image-view.c',
	'eog-file-selection.c',
	'eog-full-screen.c',
	'eog-pixbuf-util.c',
	'eog-transform.c',
	'eog-image.c',
	'eog-image-jpeg.c',
	'eog-image-save-info.c',
	'eog-save-dialog-helper.c',
	'eog-save-as-dialog-helper.c',
	'eog-image-cache.c',
	'eog-image-list.c',
	'eog-uri-converter.c',
	'eog-scroll-view.c',
	'eog-info-view.c',
	'eog-info-view-detail.c',
	'eog-info-view-file.c',
	'eog-info-view-exif.c',
	'eog-metadata-reader.c',
	'eog-hig-dialog.c',
	'eog-horizontal-splitter.c',
	'eog-vertical-splitter.c',
	'eog-wrap-list.c',
	'eog-collection-item.c',
	'eog-canvas-pixbuf.c',
	'eog-util.c',
	'uta.c',
	'cursors.c',
	'zoom.c',
]

libeog = static_library(
	'eog',
	libeog_sources + libeog_marshal,
	include_directories: [root_inc, libeog_inc, jpegutils_inc],
	c_args: [
		'-DGNOMELOCALEDIR="@0@"'.format(localedir),
		'-DG_LOG_DOMAIN="Eog"',
		'-DHAVE_COLLECTION',
		'-DDATADIR="@0@"'.format(datadir),
	],
	dependencies: eog_deps,
)
