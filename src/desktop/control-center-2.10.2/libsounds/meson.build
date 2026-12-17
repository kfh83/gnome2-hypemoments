libsounds = static_library('sounds',
	'sound-event.c',
	'sound-properties.c',
	'sound-view.c',
	include_directories: root_inc,
	dependencies: [gtk_dep, gnomeui_dep, vfs_dep],
)
libsounds_dep = declare_dependency(
	link_with: libsounds,
	include_directories: root_inc,
	dependencies: [gtk_dep, gnomeui_dep, vfs_dep],
)
