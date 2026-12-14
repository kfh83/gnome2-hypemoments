libglade = shared_library('glade-2.0',
	'glade-gtk.c',
	'glade-init.c',
	'glade-parser.c',
	'glade-xml.c',
	# The library's own names that start with an underscore stay out of its interface.
	link_args: '-Wl,--version-script=' + meson.current_source_dir() / 'libglade.map',
	link_depends: 'libglade.map',
	soversion: '0',
	version: '0.0.7',
	c_args: [
		'-DG_LOG_DOMAIN="libglade"',
		'-DGLADE_LIBDIR="@0@"'.format(libdir),
	],
	include_directories: root_inc,
	dependencies: [glib_dep, atk_dep, gtk_dep, libxml_dep],
	install: true,
	install_rpath: install_rpath,
)
install_headers(
	'glade.h',
	'glade-build.h',
	'glade-init.h',
	'glade-parser.h',
	'glade-xml.h',
	install_dir: includedir / 'libglade-2.0/glade',
)

libglade_dep = declare_dependency(
	link_with: libglade,
	include_directories: root_inc,
	dependencies: [glib_dep, gtk_dep, libxml_dep],
)
meson.override_dependency('libglade-2.0', libglade_dep)
