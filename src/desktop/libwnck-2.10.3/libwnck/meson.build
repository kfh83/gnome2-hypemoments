wnck_headers = files(
	'application.h',
	'class-group.h',
	'libwnck.h',
	'pager.h',
	'screen.h',
	'selector.h',
	'tasklist.h',
	'util.h',
	'window-action-menu.h',
	'window.h',
	'workspace.h',
)
header_dir = includedir / 'libwnck-1.0/libwnck'
install_headers(wnck_headers, install_dir: header_dir)

enum_types = gnome.mkenums_simple('wnck-enum-types',
	sources: wnck_headers,
	body_prefix: '#include <libwnck/libwnck.h>',
	install_header: true,
	install_dir: header_dir,
)
marshal = gnome.genmarshal('wnck-marshal', sources: 'wnck-marshal.list', prefix: '_wnck_marshal', internal: true)

resources = gnome.compile_resources('wnck-resources', 'libwnck.gresource.xml', c_name: '_wnck_resources')

libwnck = shared_library('wnck-1',
	'application.c',
	'class-group.c',
	'pager-accessible-factory.c',
	'pager-accessible.c',
	'pager.c',
	'screen.c',
	'selector.c',
	'tasklist.c',
	'util.c',
	'window-action-menu.c',
	'window.c',
	'workspace-accessible-factory.c',
	'workspace-accessible.c',
	'workspace.c',
	'xutils.c',
	enum_types,
	marshal,
	resources,
	include_directories: root_inc,
	dependencies: [
		gtk_dep,
		x11_dep,
		dependency('libstartup-notification-1.0', version: '>= 0.4'),
		dependency('xres'),
	],
	link_args: '-Wl,--version-script=' + meson.current_source_dir() / 'libwnck.map',
	link_depends: 'libwnck.map',
	version: '16.0.2',
	install: true,
)
libwnck_dep = declare_dependency(
	sources: enum_types[1],
	include_directories: root_inc,
	link_with: libwnck,
	dependencies: gtk_dep,
	version: meson.project_version(),
)
meson.override_dependency('libwnck-1.0', libwnck_dep)

configure_file(
	input: '../libwnck-1.0.pc.in',
	output: 'libwnck-1.0.pc',
	configuration: {
		'prefix': prefix,
		'exec_prefix': prefix,
		'libdir': libdir,
		'includedir': includedir,
		'VERSION': meson.project_version(),
	},
	install_dir: libdir / 'pkgconfig',
)

# Programs to try the library by hand
foreach name : ['test-pager', 'test-tasklist', 'test-wnck']
	executable(name, name + '.c', dependencies: libwnck_dep)
endforeach
