subdir('util')
subdir('widgets')
subdir('e-table')
subdir('e-text')
subdir('menus')
subdir('shortcut-bar')
subdir('a11y')

libgal = library('gal-' + gal_api_version,
	'bogus_automake_hack.c',
	link_whole: [
		libutil,
		libwidgets,
		libetable,
		libetext,
		libgalmenus,
		libshortcut_bar,
	],
	link_with: libgal_a11y,
	dependencies: gal_deps,
	version: '0.0.0',
	install: true,
	install_rpath: install_rpath,
)

gal_dep = declare_dependency(
	link_with: [libgal, libgal_a11y],
	include_directories: [root_inc],
	sources: [e_marshal_h],
	dependencies: [
		gtk_dep,
		libgnomecanvas_dep,
		libxml_dep,
		libglade_dep,
		libgnomeui_dep,
		libgnomeprint_dep,
	],
	variables: {
		'GAL_API_VERSION': gal_api_version,
	},
)

meson.override_dependency('gal-' + gal_api_version, gal_dep)
