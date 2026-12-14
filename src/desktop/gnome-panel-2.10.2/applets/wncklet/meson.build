applet_programs += {name: executable('wnck-applet',
	'showdesktop.c',
	'window-list.c',
	'window-menu.c',
	'wncklet.c',
	'workspace-switcher.c',
	c_args: [
		standard_args,
		'-DPAGER_GLADEDIR="@0@"'.format(gladedir),
		'-DTASKLIST_GLADEDIR="@0@"'.format(gladedir),
	],
	include_directories: root_inc,
	dependencies: [applet_dep, libglade_dep, wnck_dep, desktop_dep],
	install: true,
	install_rpath: install_rpath,
	install_dir: libexecdir,
)}
install_data('window-list.glade', 'workspace-switcher.glade', install_dir: gladedir)
install_data(
	'GNOME_ShowDesktopApplet.xml',
	'GNOME_WindowListApplet.xml',
	'GNOME_WindowMenuApplet.xml',
	'GNOME_WorkspaceSwitcherApplet.xml',
	install_dir: uidir,
)
