peditor_marshal = gnome.genmarshal('gconf-property-editor-marshal',
	sources: 'gconf-property-editor-marshal.list',
	prefix: 'gconf_property_editor_marshal',
)

libcommon_inc = include_directories('.')

libcommon = static_library('common',
	'activate-settings-daemon.c',
	'capplet-util.c',
	'gconf-property-editor.c',
	'file-transfer-dialog.c',
	'gnome-theme-info.c',
	'wm-common.c',
	'capplet-stock-icons.c',
	'theme-thumbnail.c',
	'gnome-theme-apply.c',
	'theme-link.c',
	peditor_marshal,
	c_args: [
		'-DGNOMELOCALEDIR="@0@"'.format(localedir),
		'-DGNOME_ICONDIR="@0@"'.format(datadir / 'pixmaps'),
		'-DG_LOG_DOMAIN="capplet-common"',
		'-DINSTALL_PREFIX="@0@"'.format(prefix),
		'-DDATADIR="@0@"'.format(datadir),
	],
	include_directories: [root_inc, libcommon_inc],
	dependencies: [
		common_deps,
		vfs_dep,
		vfs_module_dep,
		metacity_dep,
		libbackground_dep,
		libwindow_settings_dep,
	],
)

libcommon_dep = declare_dependency(
	link_with: libcommon,
	sources: peditor_marshal[1],
	include_directories: [root_inc, libcommon_inc],
	dependencies: [
		common_deps,
		vfs_dep,
		metacity_dep,
		libbackground_dep,
		libwindow_settings_dep,
	],
)

executable('gnome-theme-test',
	'gnome-theme-test.c',
	dependencies: libcommon_dep,
)
