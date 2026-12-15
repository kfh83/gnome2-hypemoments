# Headers and gswitchit.pc are installed by gnome-applets, matching upstream's INCLUDE_GSWITCHIT_DEVEL=false.
libgswitchit = static_library('gswitchit',
	'gnome-startup.c',
	'gswitchit_config.c',
	'gswitchit_engine.c',
	'gswitchit_plugin_manager.c',
	'gswitchit_util.c',
	c_args: [
		'-DG_LOG_DOMAIN="GSwitchIt"',
		'-DSYS_PLUGIN_DIR="@0@/"'.format(libdir / 'gswitchit'),
	],
	include_directories: root_inc,
	dependencies: [gnomeui_dep, gnome_desktop_dep, gconf_dep, xkl_dep, x11_dep],
)
libgswitchit_dep = declare_dependency(
	link_with: libgswitchit,
	include_directories: root_inc,
	dependencies: [xkl_dep, x11_dep],
)
