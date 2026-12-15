libdialogs = static_library(
	'dialogs',
	'gedit-dialog-uri.c',
	'gedit-dialog-goto-line.c',
	'gedit-dialog-replace.c',
	'gedit-preferences-dialog.c',
	'gedit-plugin-manager.c',
	'gedit-plugin-program-location-dialog.c',
	'gedit-encodings-dialog.c',
	'gedit-page-setup-dialog.c',
	'gedit-close-confirmation-dialog.c',
	include_directories: [root_inc, gedit_inc],
	c_args: [
		'-DGNOME_ICONDIR="@0@"'.format(datadir / 'pixmaps'),
		'-DGEDIT_GLADEDIR="@0@"'.format(datadir / 'gedit-2/glade/'),
	],
	dependencies: gedit_deps,
)

install_data(
	'uri.glade2',
	'goto-line.glade2',
	'replace.glade2',
	'plugin-manager.glade2',
	'gedit-preferences.glade2',
	'program-location-dialog.glade2',
	'gedit-encodings-dialog.glade2',
	'page-setup-dialog.glade2',
	install_dir: datadir / 'gedit-2/glade',
)
