applet_programs += {'mini-commander/src': executable('mini_commander_applet',
	'about.c',
	'cmd_completion.c',
	'command_line.c',
	'exec.c',
	'help.c',
	'history.c',
	'macro.c',
	'mini-commander_applet.c',
	'preferences.c',
	include_directories: root_inc,
	dependencies: [applet_deps, glade_dep],
	install: true,
	install_dir: libexecdir,
	install_rpath: install_rpath,
)}
glade_files += files('mini-commander.glade')
icon_files += files('gnome-mini-commander.png')
schema_files += files('mini-commander.schemas.in', 'mini-commander-global.schemas.in')
server_files += files('GNOME_MiniCommanderApplet.server.in.in')
ui_files += files('GNOME_MiniCommanderApplet.xml')
install_default_macros = executable('mc-install-default-macros',
	'mc-install-default-macros.c',
	include_directories: root_inc,
	dependencies: applet_deps,
	install: true,
	install_dir: libexecdir / 'gnome-applets',
	install_rpath: install_rpath,
)
