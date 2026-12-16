subdir('file-manager')

shell_idl = custom_target(
	input: 'nautilus-shell-interface.idl',
	output: ['nautilus-shell-interface.h', 'nautilus-shell-interface-common.c', 'nautilus-shell-interface-skels.c',
		'nautilus-shell-interface-stubs.c'],
	command: [orbit_idl, '--output-dir', '@OUTDIR@', idl_args, '@INPUT@'],
)

program_args = [
	'-DDATADIR="@0@"'.format(datadir),
	'-DLIBDIR="@0@"'.format(libdir),
	'-DNAUTILUS_DATADIR="@0@"'.format(pkgdatadir),
	'-DGLADEDIR="@0@"'.format(gladedir),
	'-DNAUTILUS_PIXMAPDIR="@0@"'.format(pixmapdir),
	'-DPREFIX="@0@"'.format(prefix),
	'-DSYSCONFDIR="@0@"'.format(sysconfdir),
]
program_inc = [root_inc, cut_n_paste_inc, include_directories('../cut-n-paste-code/widgets/gimphwrapbox')]

nautilus = executable('nautilus',
	shell_idl,
	'nautilus-application.c',
	'nautilus-bookmark-list.c',
	'nautilus-bookmark-parsing.c',
	'nautilus-bookmarks-window.c',
	'nautilus-connect-server-dialog.c',
	'nautilus-connect-server-dialog-nonmain.c',
	'nautilus-desktop-window.c',
	'nautilus-emblem-sidebar.c',
	'nautilus-file-management-properties.c',
	'nautilus-first-time-druid.c',
	'nautilus-freedesktop-dbus.c',
	'nautilus-history-sidebar.c',
	'nautilus-image-properties-page.c',
	'nautilus-information-panel.c',
	'nautilus-location-bar.c',
	'nautilus-location-dialog.c',
	'nautilus-location-entry.c',
	'nautilus-main.c',
	'nautilus-navigation-action.c',
	'nautilus-navigation-bar.c',
	'nautilus-navigation-window-menus.c',
	'nautilus-navigation-window.c',
	'nautilus-notes-viewer.c',
	'nautilus-property-browser.c',
	'nautilus-self-check-functions.c',
	'nautilus-shell.c',
	'nautilus-side-pane.c',
	'nautilus-sidebar-title.c',
	'nautilus-signaller.c',
	'nautilus-spatial-window.c',
	'nautilus-throbber.c',
	'nautilus-window-manage-views.c',
	'nautilus-window-menus.c',
	'nautilus-window-toolbars.c',
	'nautilus-window.c',
	'nautilus-zoom-control.c',
	c_args: program_args,
	include_directories: program_inc,
	link_with: file_manager_lib,
	dependencies: [private_dep, exif_dep, popt_dep],
	install: true,
	install_rpath: install_rpath,
)

executable('nautilus-file-management-properties',
	'nautilus-file-management-properties.c',
	'nautilus-file-management-properties-main.c',
	c_args: program_args,
	include_directories: program_inc,
	dependencies: [private_dep, popt_dep],
	install: true,
	install_rpath: install_rpath,
)

executable('nautilus-connect-server',
	'nautilus-connect-server-dialog.c',
	'nautilus-connect-server-dialog-main.c',
	'nautilus-location-entry.c',
	c_args: program_args,
	include_directories: program_inc,
	dependencies: [private_dep, popt_dep],
	install: true,
	install_rpath: install_rpath,
)

install_data(
	'nautilus-shell-ui.xml',
	'nautilus-navigation-window-ui.xml',
	'nautilus-spatial-window-ui.xml',
	install_dir: uidir,
)
install_data('nautilus-bookmarks-window.glade', 'nautilus-file-management-properties.glade', install_dir: gladedir)

shell_server = custom_target(
	input: 'Nautilus_shell.server.in',
	output: '@BASENAME@',
	command: [merge_command, '--ba-style'],
	env: merge_env,
	install: true,
	install_dir: serverdir,
)
custom_target(
	input: 'network-scheme.desktop.in',
	output: '@BASENAME@',
	command: [merge_command, '--desktop-style'],
	env: merge_env,
	install: true,
	install_dir: datadir / 'applications',
)

# Runs the program's built-in checks.
if run_gconf.found() and run_bonobo.found()
	# The server file names the program without a folder, so the build's comes first in the search path.
	check_env = environment(test_env + {
		'BONOBO_ACTIVATION_SERVER': activation_server.full_path(),
		'BONOBO_ACTIVATION_PATH': meson.current_build_dir(),
	})
	check_env.prepend('PATH', meson.current_build_dir())
	# The session changes the current folder, so the programs need whole paths.
	test('self-checks', run_bonobo,
		args: [python, '--', run_gconf.full_path(), gconfd.full_path(), gconftool.full_path(), with_display.full_path(),
			nautilus.full_path(), '--check', '--g-fatal-warnings'],
		env: check_env,
		depends: [activation_server, gconfd, gconftool, nautilus, shell_server],
	)
endif
