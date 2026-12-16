test_env = environment({
	'LC_ALL': 'C.UTF-8',
	'TZ': 'UTC',
	'G_TEST_SRCDIR': meson.current_source_dir(),
	'GNOME_VFS_MODULE_PATH': vfs_dep.get_variable('modules', default_value: ''),
	'GNOME_VFS_MODULE_CONFIG_PATH': vfs_dep.get_variable('module_config', default_value: ''),
	'DBUS_SYSTEM_BUS_ADDRESS': 'unix:path=/nonexistent',
	'GNOME_ACCESSIBILITY': '0',
})
test_env.set('LIBGLADE_MODULE_PATH',
	gnomeui_dep.get_variable('glade_modules', default_value: ''),
	bonoboui_dep.get_variable('glade_modules', default_value: ''),
)

test_wait_lib = static_library('cc-test-wait',
	'wait.c',
	dependencies: glib_dep,
)
test_wait_dep = declare_dependency(
	link_with: test_wait_lib,
	include_directories: include_directories('.'),
)

fake_logind_lib = static_library('cc-fake-logind',
	'fake-logind.c',
	dependencies: gio_dep,
)
fake_logind_dep = declare_dependency(
	link_with: fake_logind_lib,
	include_directories: include_directories('.'),
	dependencies: gio_dep,
)

# 1. Theme symlinking into ~/.themes and prefix / XDG_DATA_HOME discovery.
test('theme', in_folder, args: executable('test-theme',
	'test-theme.c',
	'../capplets/common/theme-link.c',
	'../capplets/common/gnome-theme-info.c',
	c_args: [
		'-DDATADIR=g_getenv ("TEST_THEME_DATADIR")',
		'-DGNOMELOCALEDIR="@0@"'.format(localedir),
	],
	include_directories: [root_inc, include_directories('../capplets/common')],
	dependencies: [common_deps, vfs_dep],
), env: test_env)

# 2. Volume key libpulse backend + dummy fallback against private PipeWire.
pipewire = find_program('pipewire', required: false)
if pipewire.found()
	test('volume', in_folder, args: [
		executable('test-volume',
			'test-volume.c',
			include_directories: [root_inc, include_directories('../gnome-settings-daemon/actions')],
			dependencies: [glib_dep, gio_dep, libacme_dep, test_wait_dep],
		),
		pipewire,
	], env: test_env)
endif

# 3. libkbdraw rendering/rotation, libgswitchit, and libxkbfile XKB preview components.
test('kbdraw', with_display, args: executable('test-kbdraw',
	'test-kbdraw.c',
	include_directories: root_inc,
	dependencies: [gtk_dep, gconf_dep, x11_dep, xkl_dep, xkbfile_dep, libkbdraw_dep, libgswitchit_dep],
), env: test_env)

# 4. VFS methods (fontilus fonts:///, gnome-thumbnail-font, themus themes:///, themus-properties-view).
test('vfs-methods', with_display, args: [
	in_folder,
	executable('test-vfs-methods',
		'test-vfs-methods.c',
		'../vfs-methods/themus/themus-properties-view.c',
		include_directories: root_inc,
		dependencies: [gtk_dep, gdk_pixbuf_dep, vfs_dep, libcommon_dep],
	),
	font_thumbnailer_exe,
	font_method_mod,
	theme_method_mod,
	meson.project_source_root() / 'vfs-methods/fontilus/font-method.conf',
	meson.project_source_root() / 'vfs-methods/themus/theme-method.conf',
], depends: [font_thumbnailer_exe, font_method_mod, theme_method_mod], env: test_env)

# 5. Theme installer (tar.gz extraction with spaces, file_theme_type NUL buffer, cleanup_tmp_dir).
test('theme-installer', with_display, args: [
	in_folder,
	executable('test-theme-installer',
		'test-theme-installer.c',
		c_args: [
			'-DGLADEDIR="@0@"'.format(meson.project_source_root() / 'capplets/theme-switcher'),
			'-DGNOMECC_DATA_DIR="@0@"'.format(pkgdatadir),
		],
		include_directories: [root_inc, include_directories('../capplets/common')],
		dependencies: [common_deps, vfs_dep, libcommon_dep],
	),
], env: test_env)

# 6. NULL-icon and NULL GConfValue regression guards.
test('null-fixes', with_display, args: executable('test-null-fixes',
	'test-null-fixes.c',
	c_args: [
		'-DGNOMELOCALEDIR="@0@"'.format(localedir),
		'-DGNOMECC_ICONS_DIR="@0@"'.format(iconsdir),
		'-DGNOMECC_DATA_DIR="@0@"'.format(pkgdatadir),
	],
	include_directories: [
		root_inc,
		include_directories('../control-center'),
		include_directories('../capplets/common'),
	],
	dependencies: [common_deps, gnome_menu_dep, libcommon_dep],
), env: test_env)

if run_gconf.found()
	# 6. libgnome-window-settings + libmetacity.so module + user WM loading.
	test('window-settings', with_display, args: [
		run_gconf.full_path(), gconfd.full_path(), gconftool.full_path(),
		in_folder,
		executable('test-window-settings',
			'test-window-settings.c',
			include_directories: root_inc,
			dependencies: [gtk_dep, gconf_dep, gnome_dep, gnomeui_dep, vfs_dep, x11_dep, libwindow_settings_dep],
		),
		metacity_wm_mod,
	], depends: [gconfd, gconftool, metacity_wm_mod], env: test_env)

	# 7. Multimedia keys: logind Suspend, xset fallback, NULL URL handler, URL substitution.
	test('multimedia-keys', with_display, args: [
		run_gconf.full_path(), gconfd.full_path(), gconftool.full_path(),
		in_folder,
		executable('test-multimedia-keys',
			'test-multimedia-keys.c',
			'../gnome-settings-daemon/eggaccelerators.c',
			c_args: gsd_args,
			include_directories: [root_inc, include_directories('../gnome-settings-daemon')],
			dependencies: [common_deps, gio_dep, libacme_dep, fake_logind_dep, test_wait_dep],
		),
	], depends: [gconfd, gconftool], env: test_env)

	# 8. gnome-settings-daemon modules: font UAF, xrdb error reset, xmodmap, screensaver, default-editor, xsettings.
	test_xsettings_lib = static_library('cc-test-xsettings',
		'../gnome-settings-daemon/gnome-settings-xsettings.c',
		gsd_idl[0],
		c_args: [
			'-DGNOMELOCALEDIR="@0@"'.format(localedir),
			'-DDATADIR=g_getenv ("TEST_GSD_DATADIR")',
		],
		include_directories: [
			root_inc,
			include_directories('../gnome-settings-daemon'),
			include_directories('../capplets/common'),
		],
		dependencies: [common_deps, orbit_dep],
	)
	test('gsd-modules', with_display, args: [
		run_gconf.full_path(), gconfd.full_path(), gconftool.full_path(),
		in_folder,
		executable('test-gsd-modules',
			'test-gsd-modules.c',
			'../gnome-settings-daemon/eggaccelerators.c',
			'../gnome-settings-daemon/gnome-settings-font.c',
			'../gnome-settings-daemon/gnome-settings-mouse.c',
			'../gnome-settings-daemon/gnome-settings-typing-break.c',
			'../gnome-settings-daemon/gnome-settings-default-editor.c',
			'../gnome-settings-daemon/gnome-settings-keybindings.c',
			'../gnome-settings-daemon/gnome-settings-screensaver.c',
			'../gnome-settings-daemon/gnome-settings-gtk1theme.c',
			'../gnome-settings-daemon/gnome-settings-accessibility-keyboard.c',
			'../gnome-settings-daemon/gnome-settings-xrdb.c',
			'../gnome-settings-daemon/gnome-settings-xmodmap.c',
			'../gnome-settings-daemon/gnome-settings-locate-pointer.c',
			'../gnome-settings-daemon/reaper.c',
			'../gnome-settings-daemon/xsettings-common.c',
			'../gnome-settings-daemon/xsettings-manager.c',
			'../capplets/common/theme-link.c',
			gsd_idl[0],
			c_args: gsd_args + [
				'-DSYSTEM_AD_DIR="@0@"'.format(meson.project_source_root() / 'gnome-settings-daemon/xrdb'),
			],
			link_with: test_xsettings_lib,
			include_directories: [
				root_inc,
				include_directories('../gnome-settings-daemon'),
				include_directories('../capplets/common'),
			],
			dependencies: [common_deps, gio_dep, orbit_dep, vfs_dep, xi_dep, test_wait_dep],
		),
		gconftool.full_path(),
		default_editor_schema_target,
	], depends: [gconfd, gconftool, default_editor_schema_target], env: test_env)

	# 9. Capplets, libbackground, libsounds WAV/Ogg, GResource rounded-rect, typing-break DrwMonitor.
	test('capplets', with_display, args: [
		run_gconf.full_path(), gconfd.full_path(), gconftool.full_path(),
		in_folder,
		executable('test-capplets',
			'test-capplets.c',
			'../capplets/background/gnome-wp-info.c',
			'../capplets/background/gnome-wp-item.c',
			'../capplets/background/gnome-wp-utils.c',
			'../capplets/background/gnome-wp-xml.c',
			'../control-center/gnomecc-rounded-rect.c',
			control_center_resources,
			'../typing-break/drw-monitor.c',
			c_args: [
				'-DGNOMELOCALEDIR="@0@"'.format(localedir),
				'-DGNOMECC_DATA_DIR="@0@"'.format(pkgdatadir),
				'-DPIXMAPS_DIR="@0@"'.format(pixmapsdir),
				'-DWALLPAPER_DATADIR="/nonexistent"',
			],
			include_directories: [
				root_inc,
				include_directories('../capplets/background'),
				include_directories('../capplets/common'),
			],
			dependencies: [
				common_deps, vfs_dep, xml_dep, xss_dep, math_dep,
				libbackground_dep, libsounds_dep,
			],
		),
		meson.project_source_root() / 'capplets/sound/sound-properties.glade',
		meson.project_source_root() / 'capplets/network/gnome-network-preferences.glade',
	], depends: [gconfd, gconftool], env: test_env)

	# 10. Sound capplet ESounD-free setup and bell_flash_to_widget(NULL).
	test('sound-capplet', with_display, args: [
		run_gconf.full_path(), gconfd.full_path(), gconftool.full_path(),
		in_folder,
		executable('test-sound-capplet',
			'test-sound-capplet.c',
			c_args: ['-DSYSCONFDIR="@0@"'.format(sysconfdir)],
			include_directories: [root_inc, include_directories('../capplets/common')],
			dependencies: [common_deps, libcommon_dep, libsounds_dep],
		),
		meson.project_source_root() / 'capplets/sound/sound-properties.glade',
	], depends: [gconfd, gconftool], env: test_env)

	# 11. Network capplet cb_add_url() first ignore host fix.
	test('network-capplet', with_display, args: [
		run_gconf.full_path(), gconfd.full_path(), gconftool.full_path(),
		in_folder,
		executable('test-network-capplet',
			'test-network-capplet.c',
			include_directories: [root_inc, include_directories('../capplets/common')],
			dependencies: [common_deps, libcommon_dep],
		),
		meson.project_source_root() / 'capplets/network/gnome-network-preferences.glade',
	], depends: [gconfd, gconftool], env: test_env)

	if run_bonobo.found()
		# 12. End-to-end gnome-settings-daemon Bonobo activation, XSETTINGS, clean takeover exit.
		test_gsd_daemon_exe = executable('test-gsd-daemon',
			'test-gsd-daemon.c',
			'../gnome-settings-daemon/xsettings-common.c',
			'../gnome-settings-daemon/xsettings-manager.c',
			gsd_idl[0], gsd_idl[1], gsd_idl[2],
			include_directories: [root_inc, include_directories('../gnome-settings-daemon')],
			dependencies: [gtk_dep, gio_dep, bonobo_dep, bonoboui_dep, bonobo_act_dep, orbit_dep, x11_dep, test_wait_dep],
		)
		gsd_daemon_env = environment({
			'LC_ALL': 'C.UTF-8',
			'TZ': 'UTC',
			'G_TEST_SRCDIR': meson.current_source_dir(),
			'GNOME_VFS_MODULE_PATH': vfs_dep.get_variable('modules', default_value: ''),
			'GNOME_VFS_MODULE_CONFIG_PATH': vfs_dep.get_variable('module_config', default_value: ''),
			'DBUS_SYSTEM_BUS_ADDRESS': 'unix:path=/nonexistent',
			'GNOME_ACCESSIBILITY': '0',
			'BONOBO_ACTIVATION_SERVER': activation_server.full_path(),
		})
		gsd_daemon_env.set('BONOBO_ACTIVATION_PATH',
			meson.project_build_root() / 'gnome-settings-daemon',
			bonobo_dep.get_variable('test_servers', default_value: ''),
		)
		test('gsd-daemon', with_display, args: [
			run_bonobo.full_path(),
			python.full_path(), '--',
			run_gconf.full_path(), gconfd.full_path(), gconftool.full_path(),
			in_folder.full_path(),
			test_gsd_daemon_exe.full_path(),
			gsd_exe.full_path(),
		], depends: [activation_server, gconfd, gconftool, gsd_exe, test_gsd_daemon_exe], env: gsd_daemon_env, timeout: 60)
	endif
endif
