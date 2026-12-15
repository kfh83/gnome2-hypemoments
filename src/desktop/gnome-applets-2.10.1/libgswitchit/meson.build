# The plugin dialog exports this library to the plugins it loads.
gswitchit_lib = static_library('gswitchit',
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
	dependencies: [applet_deps, xkl_dep, x11_dep],
)

install_headers('gswitchit_config.h', 'gswitchit_plugin.h', subdir: 'libgswitchit')
import('pkgconfig').generate(
	name: 'GSwitchIt',
	filebase: 'gswitchit',
	description: 'GSwitchIt shared library (for plugin development)',
)
