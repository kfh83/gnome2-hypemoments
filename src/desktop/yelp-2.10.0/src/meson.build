yelp_marshal = gnome.genmarshal('yelp-marshal',
	sources: 'yelp-marshal.list',
	prefix: 'yelp_marshal',
)

mozilla_include_subdirs = [
	'.',
	'dom',
	'find',
	'gtkembedmoz',
	'pref',
	'webbrwsr',
	'string',
	'webshell',
	'commandhandler',
	'xpcom',
]
mozilla_isystem_args = []
foreach d : mozilla_include_subdirs
	mozilla_isystem_args += ['-isystem', d == '.' ? mozilla_include_root : mozilla_include_root / d]
endforeach

yelp_c_args = [
	'-DG_LOG_DOMAIN="Yelp"',
	'-DPREFIX="@0@"'.format(prefix),
	'-DSYSCONFDIR="@0@"'.format(sysconfdir),
	'-DDATADIR="@0@"'.format(datadir),
	'-DLIBDIR="@0@"'.format(libdir),
	'-DIMAGEDIR="@0@"'.format(datadir / 'images/yelp'),
	'-DSERVERDIR="@0@"'.format(libexecdir),
	'-DBINDIR="@0@"'.format(bindir),
	'-DMOZILLA_HOME="@0@"'.format(mozilla_home),
] + mozilla_isystem_args

yelp_cpp_args = yelp_c_args + [
	'-include', mozilla_include_root / 'mozilla-config.h',
]

libyelp_sources = [
	yelp_idl,
	yelp_marshal,
	'yelp-base.c',
	'yelp-bookmarks.c',
	'yelp-cache.c',
	'yelp-db-pager.c',
	'yelp-error.c',
	'yelp-gecko-utils.cpp',
	'yelp-html-gecko.c',
	'yelp-io-channel.c',
	'yelp-pager.c',
	'yelp-settings.c',
	'yelp-toc-pager.c',
	'yelp-utils.c',
	'yelp-window.c',
	'yelp-xslt-pager.c',
]

if enable_man
	libyelp_sources += ['yelp-man-parser.c', 'yelp-man-pager.c']
endif

if enable_info
	libyelp_sources += ['yelp-info-pager.c', 'yelp-info-parser.c']
endif

src_inc = [root_inc, idl_inc, include_directories('.')]

libyelp = static_library('yelp', libyelp_sources,
	c_args: yelp_c_args,
	cpp_args: yelp_cpp_args,
	include_directories: src_inc,
	dependencies: yelp_deps,
)
libyelp_dep = declare_dependency(
	link_with: libyelp,
	sources: [yelp_idl[0], yelp_marshal[1]],
	include_directories: src_inc,
	dependencies: yelp_deps,
)

yelp = executable('yelp', 'yelp-main.c',
	c_args: yelp_c_args,
	dependencies: libyelp_dep,
	install: true,
	build_rpath: mozilla_build_home,
	install_rpath: install_rpath,
)

install_symlink('gnome-help',
	pointing_to: 'yelp',
	install_dir: get_option('bindir'),
)

yelp_server = custom_target(
	input: 'GNOME_Yelp.server.in',
	output: 'GNOME_Yelp.server',
	command: [merge_command, '--ba-style'],
	env: merge_env,
	install: true,
	install_dir: serverdir,
)

# Helper programs for trying URI resolution and pagers by hand
executable('test-uri', 'test-uri.c',
	c_args: yelp_c_args,
	dependencies: libyelp_dep,
	build_rpath: mozilla_build_home,
)
if enable_man
	executable('test-man-parser', 'test-man-parser.c',
		c_args: yelp_c_args,
		dependencies: libyelp_dep,
		build_rpath: mozilla_build_home,
	)
	executable('test-pager', 'test-pager.c',
		c_args: yelp_c_args,
		dependencies: libyelp_dep,
		build_rpath: mozilla_build_home,
	)
endif
