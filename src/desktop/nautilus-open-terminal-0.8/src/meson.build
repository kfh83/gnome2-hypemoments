open_terminal_module = shared_module('nautilus-open-terminal',
	'nautilus-open-terminal.c',
	'open-terminal.c',
	include_directories: [root_inc],
	dependencies: [glib_dep, gtk_dep, gconf_dep, vfs_dep, gnome_desktop_dep, nautilus_ext_dep],
	install: true,
	install_dir: extensiondir,
	install_rpath: install_rpath,
)
