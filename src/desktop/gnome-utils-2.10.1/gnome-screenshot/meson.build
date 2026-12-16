screenshot_resources = gnome.compile_resources('screenshot-resources',
	'screenshot-icons.gresource.xml',
)

screenshot_cflags = [
	'-DPREFIX="@0@"'.format(prefix),
	'-DSYSCONFDIR="@0@"'.format(sysconfdir),
	'-DLIBDIR="@0@"'.format(libdir),
	'-DDATADIR="@0@"'.format(datadir),
	'-DGNOMELOCALEDIR="@0@"'.format(localedir),
	'-DGLADEDIR="@0@"'.format(datadir / 'gnome-screenshot/glade'),
]

executable('gnome-screenshot',
	[
		'gnome-panel-screenshot.c',
		'screenshot-dialog.c',
		'screenshot-shadow.c',
		'screenshot-utils.c',
		'gnome-egg-xfer-dialog.c',
		'screenshot-save.c',
		'screenshot-xfer.c',
		screenshot_resources,
	],
	include_directories: [top_inc],
	c_args: screenshot_cflags,
	dependencies: [gtk_dep, libgnomeui_dep, libglade_dep, x11_dep, xext_dep, m_dep],
	export_dynamic: true,
	install: true,
	install_rpath: install_rpath,
)

install_symlink('gnome-panel-screenshot',
	pointing_to: 'gnome-screenshot',
	install_dir: get_option('bindir'),
)

install_data('gnome-screenshot.glade', install_dir: datadir / 'gnome-screenshot/glade')

custom_target(
	input: 'gnome-screenshot.schemas.in',
	output: 'gnome-screenshot.schemas',
	command: [merge_xml, msgfmt, meson.project_source_root() / 'po', '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: sysconfdir / 'gconf/schemas',
)

meson.add_install_script(
	install_schemas,
	gconftool.full_path(),
	sysconfdir,
	sysconfdir / 'gconf/schemas/gnome-screenshot.schemas',
	skip_if_destdir: true,
)
