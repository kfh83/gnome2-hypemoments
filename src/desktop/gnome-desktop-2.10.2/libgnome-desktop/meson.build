desktop_inc = include_directories('.')

libgnome_desktop = shared_library('gnome-desktop-2',
	'gnome-desktop-item.c',
	'gnome-ditem-edit.c',
	'gnome-hint.c',
	c_args: ['-DGNOME_CORE_INTERNAL', '-DKDE_ICONDIR="@0@"'.format(get_option('kde_datadir') / 'icons')],
	include_directories: [root_inc, desktop_inc],
	dependencies: [
		common_deps,
		vfs_dep,
		xml_dep,
		dependency('gconf-2.0'),
		dependency('libgnomecanvas-2.0', include_type: 'system'),
		dependency('libstartup-notification-1.0', version: '>= 0.5'),
		dependency('x11'),
	],
	version: '2.2.3',
	install: true,
	install_rpath: install_rpath,
)
gnome_desktop_dep = declare_dependency(
	include_directories: desktop_inc,
	link_with: libgnome_desktop,
	dependencies: common_deps,
	version: meson.project_version(),
)
meson.override_dependency('gnome-desktop-2.0', gnome_desktop_dep)

header_dir = includedir / 'gnome-desktop-2.0'
install_headers('libgnome/gnome-desktop-item.h', install_dir: header_dir / 'libgnome')
install_headers('libgnomeui/gnome-ditem-edit.h', 'libgnomeui/gnome-hint.h', install_dir: header_dir / 'libgnomeui')
configure_file(
	input: 'gnome-desktop-2.0.pc.in',
	output: 'gnome-desktop-2.0.pc',
	configuration: {
		'prefix': prefix,
		'exec_prefix': prefix,
		'libdir': libdir,
		'includedir': includedir,
		'STARTUP_NOTIFICATION_PACKAGE': 'libstartup-notification-1.0',
		'VERSION': meson.project_version(),
	},
	install_dir: libdir / 'pkgconfig',
)

# Programs to try the library by hand
foreach name : ['test-ditem', 'test-ditem-edit', 'test-hint']
	executable(name, name + '.c', include_directories: root_inc, dependencies: [gnome_desktop_dep, vfs_dep])
endforeach
