keyboard_marshal = gnome.genmarshal('keyboard-marshal',
	sources: 'keyboard-marshal.list',
	prefix: 'keyboard_marshal',
)

libkbdraw = static_library('kbdraw',
	'keyboard-drawing.c',
	keyboard_marshal,
	include_directories: root_inc,
	dependencies: [gtk_dep, x11_dep, math_dep],
)
libkbdraw_dep = declare_dependency(
	link_with: libkbdraw,
	sources: keyboard_marshal[1],
	include_directories: root_inc,
	dependencies: [gtk_dep, x11_dep],
)
