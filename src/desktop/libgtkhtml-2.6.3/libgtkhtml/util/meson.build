marshal = gnome.genmarshal('htmlmarshal', sources: 'htmlmarshal.list', prefix: 'html_marshal')
gtkhtml_sources += files('htmlatomlist.c', 'htmlglobalatoms.c', 'htmlstream.c', 'rfc1738.c', 'htmlstreambuffer.c')
gtkhtml_sources += marshal
install_headers(
	'htmlatomlist.h',
	'htmlglobalatoms.h',
	'htmlstreambuffer.h',
	'htmlglobalatomlist.h',
	'rfc1738.h',
	'htmlstream.h',
	subdir: headers_dir / 'util',
)

