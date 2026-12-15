libshortcut_bar = static_library('shortcut-bar',
	e_marshal_h,
	'e-group-bar.c',
	'e-icon-bar-bg-item.c',
	'e-icon-bar.c',
	'e-shortcut-bar.c',
	'e-shortcut-model.c',
	'e-vscrolled-bar.c',
	include_directories: root_inc,
	dependencies: gal_deps,
	c_args: ['-DG_LOG_DOMAIN="shortcut-bar"'],
)

install_headers(
	'e-group-bar.h',
	'e-icon-bar-bg-item.h',
	'e-icon-bar.h',
	'e-shortcut-bar.h',
	'e-shortcut-model.h',
	'e-vscrolled-bar.h',
	subdir: gal_incdir / 'shortcut-bar',
)
