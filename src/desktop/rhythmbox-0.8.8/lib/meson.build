lib_inc = include_directories('.')

rb_marshal = gnome.genmarshal('rb-marshal',
	sources: 'rb-marshal.list',
	prefix: 'rb_marshal',
	valist_marshallers: false,
)

rb_marshal_h = rb_marshal[1]

librb_sources = [
	'disclosure-widget.c',
	'eel-gconf-extensions.c',
	'eggtrayicon.c',
	'gsequence.c',
	'rb-bonobo-helpers.c',
	'rb-cut-and-paste-code.c',
	'rb-debug.c',
	'rb-dialog.c',
	'rb-file-helpers.c',
	'rb-file-monitor.c',
	'rb-glade-helpers.c',
	'rb-playlist.c',
	'rb-stock-icons.c',
	'rb-string-helpers.c',
	'rb-thread-helpers.c',
	'rb-tree-dnd.c',
	'rb-util.c',
	rb_marshal,
]

librb = static_library('rb',
	librb_sources,
	include_directories: [top_inc, lib_inc, include_directories('../rhythmdb')],
	dependencies: rb_deps,
	c_args: common_c_args + ['-DG_LOG_DOMAIN="Rhythmbox"'],
)
