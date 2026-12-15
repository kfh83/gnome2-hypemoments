gsv_public_headers = [
	'gtksourcebuffer.h',
	'gtksourceiter.h',
	'gtksourcetag.h',
	'gtksourceview.h',
	'gtksourcelanguage.h',
	'gtksourcelanguagesmanager.h',
	'gtksourcetagstyle.h',
	'gtksourcetagtable.h',
	'gtksourcestylescheme.h',
	'gtksourcemarker.h',
	'gtksourceprintjob.h',
]

gsv_header_dir = 'gtksourceview-1.0/gtksourceview'

install_headers(gsv_public_headers, subdir: gsv_header_dir)

gsv_marshal = gnome.genmarshal('gtksourceview-marshal',
	sources: 'gtksourceview-marshal.list',
	prefix: 'gtksourceview_marshal',
	internal: false,
)

gsv_enums = gnome.mkenums('gtksourceview-typebuiltins',
	sources: gsv_public_headers,
	h_template: 'gtksourceview-typebuiltins.h.in',
	c_template: 'gtksourceview-typebuiltins.c.in',
	install_header: true,
	install_dir: includedir / gsv_header_dir,
)

gsv_sources = [
	'gtksourcebuffer.c',
	'gtksourceiter.c',
	'gtksourcetag.c',
	'gtksourceview.c',
	'gtksourceundomanager.c',
	'gtktextregion.c',
	'gtksourceregex.c',
	'gtksourcelanguage.c',
	'gtksourcelanguagesmanager.c',
	'gtksourceview-i18n.c',
	'gtksourcetagtable.c',
	'gtksourcestylescheme.c',
	'gtksourcemarker.c',
	'gtksourceprintjob.c',
]

libgtksourceview = shared_library('gtksourceview-1.0',
	gsv_sources,
	gsv_marshal,
	gsv_enums,
	include_directories: [top_inc],
	dependencies: gsv_deps,
	c_args: [
		'-DDATADIR="' + datadir + '"',
		'-DG_LOG_DOMAIN="GtkSourceView"',
		'-D_GNU_SOURCE',
	],
	version: '0.0.0',
	soversion: '0',
	install: true,
	install_rpath: install_rpath,
)

libgtksourceview_dep = declare_dependency(
	link_with: libgtksourceview,
	include_directories: [top_inc],
	sources: [gsv_enums[1]],
	dependencies: gsv_deps,
)

meson.override_dependency('gtksourceview-1.0', libgtksourceview_dep)

subdir('language-specs')
