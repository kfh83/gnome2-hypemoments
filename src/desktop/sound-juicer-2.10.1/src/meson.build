src_inc = include_directories('.')

sj_marshal = gnome.genmarshal('sj-metadata-marshal',
	sources: 'sj-metadata-marshal.list',
	prefix: 'metadata_marshal',
	valist_marshallers: false,
)

sj_c_args = [
	'-DGNOMELOCALEDIR="@0@"'.format(localedir),
	'-DDATADIR="@0@"'.format(datadir),
	'-DPREFIX="@0@"'.format(prefix),
	'-DLIBDIR="@0@"'.format(libdir),
	'-DSYSCONFDIR="@0@"'.format(sysconfdir),
	'-DPIXMAPDIR="@0@"'.format(datadir / 'pixmaps'),
	'-DPKGDATADIR="@0@"'.format(pkgdatadir),
]

sj_lib = static_library('sj-core',
	[
		'sj-error.c',
		'sj-extractor.c',
		'sj-genres.c',
		'sj-metadata.c',
		'sj-metadata-musicbrainz.c',
		'sj-structures.c',
		'sj-util.c',
		sj_marshal,
	],
	include_directories: [top_inc, src_inc],
	dependencies: sj_deps,
	c_args: sj_c_args,
)

executable('sound-juicer',
	[
		'sj-about.c',
		'sj-extracting.c',
		'sj-main.c',
		'sj-prefs.c',
		'sj-profile-chooser.c',
		sj_marshal[1],
	],
	include_directories: [top_inc, src_inc],
	link_with: sj_lib,
	dependencies: sj_deps,
	c_args: sj_c_args,
	export_dynamic: true,
	install: true,
	install_rpath: install_rpath,
)
