# Each folder adds its sources to the library and installs its public headers.
gtkhtml_sources = files('gtkhtmlcontext.c')
install_headers('gtkhtmlcontext.h', 'gtkhtml.h', subdir: headers_dir)

subdir('util')
subdir('css')
subdir('document')
subdir('dom')
subdir('layout')
subdir('graphics')
subdir('view')
subdir('a11y')

gtkhtml = library('gtkhtml-2', gtkhtml_sources,
	c_args: '-DG_LOG_DOMAIN="GtkHtml"',
	include_directories: root_inc,
	dependencies: gtkhtml_deps,
	version: '0.0.0',
	install: true,
)
gtkhtml_dep = declare_dependency(
	link_with: gtkhtml,
	include_directories: root_inc,
	dependencies: [glib_dep, gtk_dep, libxml_dep],
)
meson.override_dependency('libgtkhtml-2.0', gtkhtml_dep)

# A program that prints atom numbers
executable('test-atoms', 'util/test-atoms.c', dependencies: gtkhtml_dep)
