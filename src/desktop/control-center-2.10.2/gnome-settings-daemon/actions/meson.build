libacme = static_library('acme',
	'acme-volume.c',
	'acme-volume-pulse.c',
	'acme-volume-dummy.c',
	include_directories: root_inc,
	dependencies: [gnomeui_dep, pulse_dep, pulse_glib_dep],
)
libacme_dep = declare_dependency(
	link_with: libacme,
	include_directories: include_directories('.'),
	dependencies: [gnomeui_dep, pulse_dep, pulse_glib_dep],
)

install_data('acme.glade', install_dir: gladedir)
install_data(
	'acme-brightness.png',
	'acme-eject.png',
	'gnome-speakernotes-muted.png',
	'gnome-speakernotes.png',
	install_dir: pixmapsdir,
)
