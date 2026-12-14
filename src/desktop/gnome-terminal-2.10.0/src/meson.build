subdir('skey')

terminal_sources = files(
	'eggaccelerators.c',
	'eggcellrendererkeys.c',
	'encoding.c',
	'profile-editor.c',
	'skey-popup.c',
	'terminal-accels.c',
	'terminal-profile.c',
	'terminal-screen.c',
	'terminal-widget-vte.c',
	'terminal-window.c',
	'terminal.c',
)
terminal_args = [
	'-DEXECUTABLE_NAME="gnome-terminal"',
	'-DSN_API_NOT_YET_FROZEN',
	'-DTERM_DATADIR="@0@"'.format(datadir),
	'-DTERM_GLADE_FILE="gnome-terminal.glade2"',
	'-DTERM_LIBDIR="@0@"'.format(libdir),
	'-DTERM_LOCALEDIR="@0@"'.format(localedir),
	'-DTERM_PKGDATADIR="@0@"'.format(datadir / 'gnome-terminal'),
	'-DTERM_PREFIX="@0@"'.format(prefix),
	'-DTERM_SYSCONFDIR="@0@"'.format(sysconfdir),
]
terminal_deps = [glib_dep, gtk_dep, x11_dep, gconf_dep, bonobo_dep, libglade_dep, gnomeui_dep, vfs_dep, startup_dep, vte_dep]

gnome_terminal = executable('gnome-terminal',
	terminal_sources,
	c_args: terminal_args + ['-DTERM_GLADE_DIR="@0@"'.format(gladedir)],
	include_directories: root_inc,
	dependencies: terminal_deps,
	link_with: skey,
	install: true,
	install_rpath: install_rpath,
)

install_data('gnome-terminal.glade2', install_dir: gladedir)
install_data('gnome-terminal.png', install_dir: datadir / 'pixmaps')
install_data('gnome-terminal.server', install_dir: libdir / 'bonobo/servers')
schemas = [custom_target(
	input: 'gnome-terminal.schemas.in',
	output: 'gnome-terminal.schemas',
	command: [merge_command, '--schemas-style'],
	env: merge_env,
	install: true,
	install_dir: schemadir,
)]
