headers = files(
	'gnome-config.h',
	'gnome-exec.h',
	'gnome-gconf.h',
	'gnome-help.h',
	'gnome-i18n.h',
	'gnome-init.h',
	'gnome-macros.h',
	'gnome-program.h',
	'gnome-score.h',
	'gnome-sound.h',
	'gnome-triggers.h',
	'gnome-url.h',
	'gnome-util.h',
	'libgnome.h',
)
install_headers(headers, subdir: 'libgnome-2.0/libgnome')

enum_types = gnome.mkenums_simple('libgnometypebuiltins',
	sources: headers,
	header_prefix: '#include <libgnome/libgnome.h>',
	install_header: true,
	install_dir: includedir / 'libgnome-2.0/libgnome',
)

log_domain = '-DG_LOG_DOMAIN="Gnome"'
score_dir_arg = '-DLIBGNOME_LOCALSTATEDIR="@0@"'.format(localstatedir)

libgnome = shared_library('gnome-2',
	'gnome-config.c',
	'gnome-exec.c',
	'gnome-gconf.c',
	'gnome-help.c',
	'gnome-i18n.c',
	'gnome-init.c',
	'gnome-program.c',
	'gnome-score.c',
	'gnome-sound.c',
	'gnome-triggers.c',
	'gnome-url.c',
	'gnome-util.c',
	enum_types,
	c_args: [log_domain, score_dir_arg],
	include_directories: root_inc,
	dependencies: [glib_dep, orbit_dep, gconf_dep, bonobo_dep, vfs_dep, popt_dep, canberra_dep],
	link_args: '-Wl,--version-script=' + meson.current_source_dir() / 'libgnome.map',
	link_depends: files('libgnome.map'),
	version: '0.1000.1',
	install: true,
	install_rpath: install_rpath,
)
libgnome_dep = declare_dependency(
	sources: enum_types[1],
	include_directories: root_inc,
	link_with: libgnome,
	dependencies: [glib_dep, orbit_dep, gconf_dep, bonobo_dep, vfs_dep, popt_dep],
	version: meson.project_version(),
	variables: {'test_files': meson.project_source_root() / 'tests'},
)
meson.override_dependency('libgnome-2.0', libgnome_dep)

gnome_open = executable('gnome-open', 'gnome-open.c',
	dependencies: libgnome_dep,
	install: true,
	install_rpath: install_rpath,
)

configure_file(
	input: 'libgnome-2.0.pc.in',
	output: 'libgnome-2.0.pc',
	configuration: {
		'prefix': prefix,
		'exec_prefix': prefix,
		'libdir': libdir,
		'includedir': includedir,
		'libexecdir': libexecdir,
		'VERSION': meson.project_version(),
	},
	install_dir: libdir / 'pkgconfig',
)
