gnome = import('gnome')
gio_dep = dependency('gio-2.0', version: '>= 2.68')

icon_theme_bridge = executable('gnome-icon-theme-bridge',
	'gnome-icon-theme-bridge.c',
	'icon-theme.c',
	gnome.compile_resources('icon-names', 'icon-names.gresource.xml', source_dir: '..', c_name: 'icon_names'),
	dependencies: gio_dep,
	install: true,
)
meson.override_find_program('gnome-icon-theme-bridge', icon_theme_bridge)
