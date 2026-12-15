gedit_inc = include_directories('.')

subdir('dialogs')

gedit_marshal = gnome.genmarshal(
	'gedit-marshal',
	sources: 'gedit-marshal.list',
	prefix: 'gedit_marshal',
)

gedit_idl = custom_target(
	'GNOME_Gedit-idl',
	input: 'GNOME_Gedit.idl',
	output: [
		'GNOME_Gedit.h',
		'GNOME_Gedit-common.c',
		'GNOME_Gedit-stubs.c',
		'GNOME_Gedit-skels.c',
	],
	command: [
		orbit_idl,
		'-I', libbonobo_idl,
		'-I', bonobo_activation_idl,
		'--output-dir=@OUTDIR@',
		'@INPUT@',
	],
)

gedit_c_args = [
	'-DDATADIR="@0@"'.format(datadir),
	'-DGNOME_ICONDIR="@0@"'.format(datadir / 'pixmaps'),
	'-DGEDIT_LOCALEDIR="@0@"'.format(localedir),
	'-DGEDIT_UI_DIR="@0@"'.format(datadir / 'gedit-2/ui/'),
	'-DGEDIT_PLUGINDIR="@0@"'.format(libdir / 'gedit-2/plugins'),
	'-DGEDIT_GLADEDIR="@0@"'.format(datadir / 'gedit-2/glade/'),
]

libgedit = static_library(
	'gedit',
	'gedit-debug.c',
	'gedit-convert.c',
	'gedit-encodings.c',
	'gedit-prefs-manager.c',
	'gedit-metadata-manager.c',
	include_directories: [root_inc, gedit_inc],
	c_args: gedit_c_args,
	dependencies: gedit_deps,
)

gedit_sources = [
	'gedit2.c',
	'gedit-mdi.c',
	'gedit-mdi-child.c',
	'gedit-document.c',
	'gedit-view.c',
	'gedit-menus.c',
	'gedit-utils.c',
	'gedit-commands.c',
	'gedit-file.c',
	'gedit-print.c',
	'gedit-session.c',
	'bonobo-mdi.c',
	'bonobo-mdi-child.c',
	'bonobo-mdi-session.c',
	'gedit-file-selector-util.c',
	'gedit-io-error-dialogs.c',
	'gedit-plugins-engine.c',
	'gedit-plugin.c',
	'gedit-prefs-manager-app.c',
	'gedit-recent.c',
	'gedit-application-server.c',
	'gedit-document-server.c',
	'gedit-window-server.c',
	'gedit-output-window.c',
	'gedit-languages-manager.c',
	'gedit-encodings-option-menu.c',
	'gedit-tooltips.c',
]

gedit_exe = executable(
	'gedit',
	gedit_sources + gedit_marshal + [gedit_idl],
	include_directories: [root_inc, gedit_inc],
	c_args: gedit_c_args,
	link_with: [libgedit, libdialogs],
	dependencies: gedit_deps,
	export_dynamic: true,
	install: true,
	install_rpath: install_rpath,
)

install_symlink(
	'gnome-text-editor',
	pointing_to: 'gedit',
	install_dir: get_option('bindir'),
)

install_headers(
	'gedit2.h',
	'gedit-file.h',
	'gedit-encodings-option-menu.h',
	'gedit-utils.h',
	'gedit-mdi.h',
	'gedit-mdi-child.h',
	'gedit-document.h',
	'gedit-view.h',
	'gedit-menus.h',
	'bonobo-mdi.h',
	'gedit-print.h',
	'bonobo-mdi-child.h',
	'gedit-plugin.h',
	'gedit-prefs-manager-app.h',
	'gedit-recent.h',
	'gedit-output-window.h',
	'gedit-encodings.h',
	'gedit-convert.h',
	'gedit-debug.h',
	'gedit-prefs-manager.h',
	'gedit-metadata-manager.h',
	install_dir: includedir / 'gedit-@0@/gedit'.format(gedit_major),
)

install_data('gedit-ui.xml', install_dir: datadir / 'gedit-2/ui')
install_data('GNOME_Gedit.idl', install_dir: datadir / 'idl')
