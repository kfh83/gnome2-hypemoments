src_inc = include_directories('.')

src_c_args = [
	'-DGTHUMB_PREFIX="@0@"'.format(prefix),
	'-DGTHUMB_SYSCONFDIR="@0@"'.format(sysconfdir),
	'-DGTHUMB_DATADIR="@0@"'.format(datadir),
	'-DGTHUMB_LIBDIR="@0@"'.format(libdir),
	'-DPIXMAPSDIR="@0@"'.format(datadir / 'pixmaps/'),
	'-DGTHUMB_GLADEDIR="@0@"'.format(gladedir),
]

libgthumb_jpegutils = static_library('gthumb-jpegutils',
	[
		'jpegutils/jpeg-data.c',
		'jpegutils/jpeg-marker.c',
		'jpegutils/jpegtran.c',
		'jpegutils/transupp.c',
	],
	include_directories: [top_inc, libgthumb_inc, include_directories('jpegutils')],
	dependencies: gthumb_deps,
	c_args: src_c_args,
)

gthumb_sources = [
	'actions.c',
	'auto-completion.c',
	'bookmark-list.c',
	'catalog-list.c',
	'dir-list.c',
	'dlg-bookmarks.c',
	'dlg-brightness-contrast.c',
	'dlg-catalog.c',
	'dlg-categories.c',
	'dlg-change-date.c',
	'dlg-color-balance.c',
	'dlg-comment.c',
	'dlg-convert.c',
	'dlg-crop.c',
	'dlg-file-utils.c',
	'dlg-hue-saturation.c',
	'dlg-image-prop.c',
	'dlg-open-with.c',
	'dlg-posterize.c',
	'dlg-preferences.c',
	'dlg-rename-series.c',
	'dlg-scale-image.c',
	'dlg-write-to-cd.c',
	'e-combo-button.c',
	'fullscreen.c',
	'gth-exif-data-viewer.c',
	'gth-exif-utils.c',
	'gth-folder-selection-dialog.c',
	'gth-image-selector.c',
	'gth-toggle-button.c',
	'gthumb-preloader.c',
	'gthumb-window.c',
	'gtkcellrendererthreestates.c',
	'gtkorientationbox.c',
	'main.c',
	gthumb_enum_h,
	gthumb_marshal_h,
]

executable('gthumb',
	gthumb_sources,
	include_directories: [top_inc, libgthumb_inc, src_inc, include_directories('jpegutils')],
	link_with: [libgthumb, libgthumb_jpegutils],
	dependencies: gthumb_deps,
	c_args: src_c_args,
	export_dynamic: true,
	install: true,
	install_rpath: install_rpath,
)

module_defs = [
	['duplicates', ['dlg-duplicates.c'], [libgthumb]],
	['jpegtran', ['dlg-jpegtran.c'], [libgthumb, libgthumb_jpegutils]],
	['pngexporter', ['catalog-png-exporter.c', 'dlg-png-exporter.c'], [libgthumb]],
	['search', ['dlg-search.c'], [libgthumb]],
	['webexporter', ['albumtheme.c', 'albumtheme-private.c', 'catalog-web-exporter.c', 'dlg-web-exporter.c'], [libgthumb]],
	['photoimporter', ['dlg-photo-importer.c'], [libgthumb]],
]

foreach m : module_defs
	shared_module(m[0],
		m[1] + [gthumb_enum_h, gthumb_marshal_h],
		include_directories: [top_inc, libgthumb_inc, src_inc, include_directories('jpegutils')],
		link_with: m[2],
		dependencies: gthumb_deps,
		c_args: src_c_args,
		install: true,
		install_dir: moduledir,
		install_rpath: install_rpath,
	)
endforeach
