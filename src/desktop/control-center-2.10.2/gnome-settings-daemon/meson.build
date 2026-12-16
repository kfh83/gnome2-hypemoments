subdir('xrdb')
subdir('actions')

gsd_idl = custom_target('GNOME_SettingsDaemon-idl',
	input: '../idl/GNOME_SettingsDaemon.idl',
	output: [
		'GNOME_SettingsDaemon.h',
		'GNOME_SettingsDaemon-common.c',
		'GNOME_SettingsDaemon-stubs.c',
		'GNOME_SettingsDaemon-skels.c',
	],
	command: [
		orbit_idl,
		'-D__GNOME_SettingsDaemon_COMPILATION',
		'-I', meson.current_source_dir() / '../idl',
		idl_args,
		'--output-dir=@OUTDIR@',
		'@INPUT@',
	],
)

gsd_args = [
	'-DGNOMELOCALEDIR="@0@"'.format(localedir),
	'-DDATADIR="@0@"'.format(datadir),
	'-DPIXMAPSDIR="@0@"'.format(pixmapsdir),
]

gsd_exe = executable('gnome-settings-daemon',
	'factory.c',
	'eggaccelerators.c',
	'gnome-settings-daemon.c',
	'gnome-settings-font.c',
	'gnome-settings-mouse.c',
	'gnome-settings-multimedia-keys.c',
	'gnome-settings-keyboard-xkb.c',
	'gnome-settings-keyboard.c',
	'gnome-settings-background.c',
	'gnome-settings-xsettings.c',
	'gnome-settings-locate-pointer.c',
	'gnome-settings-accessibility-keyboard.c',
	'gnome-settings-screensaver.c',
	'gnome-settings-default-editor.c',
	'gnome-settings-gtk1theme.c',
	'gnome-settings-xrdb.c',
	'xsettings-common.c',
	'xsettings-manager.c',
	'gnome-settings-keybindings.c',
	'gnome-settings-typing-break.c',
	'reaper.c',
	'gnome-settings-xmodmap.c',
	'../capplets/common/theme-link.c',
	gsd_idl,
	c_args: gsd_args,
	include_directories: [root_inc, include_directories('../capplets/common')],
	dependencies: [
		common_deps,
		gio_dep,
		orbit_dep,
		vfs_dep,
		xkl_dep,
		libbackground_dep,
		libgswitchit_dep,
		libwindow_settings_dep,
		libacme_dep,
		xi_dep,
		math_dep,
	],
	install: true,
	install_dir: libexecdir,
	install_rpath: install_rpath,
)

install_data('modmap-dialog.glade', install_dir: gladedir)

configure_file(
	input: 'GNOME_SettingsDaemon.server.in',
	output: 'GNOME_SettingsDaemon.server',
	configuration: {'LIBEXECDIR': libexecdir},
	install_dir: serverdir,
)
