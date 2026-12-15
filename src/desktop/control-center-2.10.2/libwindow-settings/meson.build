libwindow_settings_args = [
	'-DGNOMELOCALEDIR="@0@"'.format(localedir),
	'-DGNOME_ICONDIR="@0@"'.format(datadir / 'pixmaps'),
	'-DG_LOG_DOMAIN="capplet-common"',
	'-DGNOME_WINDOW_MANAGER_MODULE_PATH="@0@"'.format(wm_module_dir),
	'-DMETACITY_THEME_DIR="@0@"'.format(datadir / 'themes'),
]

libgnome_window_settings = shared_library('gnome-window-settings',
	'gnome-window-manager.c',
	'gnome-wm-manager.c',
	c_args: libwindow_settings_args,
	include_directories: root_inc,
	dependencies: [common_deps, gmodule_dep],
	version: '1.0.0',
	soversion: '1',
	install: true,
	install_rpath: install_rpath,
)

libwindow_settings_dep = declare_dependency(
	link_with: libgnome_window_settings,
	include_directories: include_directories('.'),
	dependencies: [gtk_dep, gnomeui_dep, gnome_desktop_dep],
	version: meson.project_version(),
)
meson.override_dependency('gnome-window-settings-2.0', libwindow_settings_dep)

install_headers(
	'gnome-window-manager.h',
	'gnome-wm-manager.h',
	subdir: 'gnome-window-settings-2.0',
)

configure_file(
	input: 'gnome-window-settings-2.0.pc.in',
	output: 'gnome-window-settings-2.0.pc',
	configuration: {
		'prefix': prefix,
		'exec_prefix': prefix,
		'libdir': libdir,
		'includedir': includedir,
		'VERSION': meson.project_version(),
	},
	install_dir: libdir / 'pkgconfig',
)

metacity_wm_mod = shared_module('metacity',
	'metacity-window-manager.c',
	c_args: libwindow_settings_args,
	include_directories: root_inc,
	dependencies: [libwindow_settings_dep, gconf_dep],
	install: true,
	install_dir: wm_module_dir,
	install_rpath: install_rpath,
)
