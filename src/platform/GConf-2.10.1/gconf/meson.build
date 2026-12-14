gconf_headers = files(
	'gconf-changeset.h',
	'gconf-client.h',
	'gconf-engine.h',
	'gconf-enum-types.h',
	'gconf-error.h',
	'gconf-listeners.h',
	'gconf-schema.h',
	'gconf-value.h',
	'gconf.h',
)
install_headers(gconf_headers, install_dir: includedir / 'gconf' / major_version / 'gconf')

gconfx = custom_target(
	input: 'GConfX.idl',
	output: ['GConfX.h', 'GConfX-common.c', 'GConfX-skels.c', 'GConfX-stubs.c'],
	command: [orbit_idl, '--output-dir', '@OUTDIR@', '@INPUT@'],
)
marshal = gnome.genmarshal('gconfmarshal', sources: 'gconfmarshal.list', prefix: 'gconf_marshal')

libgconf = library('gconf-' + major_version,
	'gconf-backend.c',
	'gconf-changeset.c',
	'gconf-client.c',
	'gconf-enum-types.c',
	'gconf-error.c',
	'gconf-internals.c',
	'gconf-listeners.c',
	'gconf-locale.c',
	'gconf-schema.c',
	'gconf-sources.c',
	'gconf-value.c',
	'gconf.c',
	gconfx,
	marshal,
	c_args: '-DG_LOG_DOMAIN="GConf"',
	include_directories: root_inc,
	dependencies: [glib_dep, orbit_dep],
	version: '4.1.0',
	install: true,
	install_rpath: install_rpath,
)

# For the programs in this package, which also use the internal headers.
gconf_dep = declare_dependency(
	sources: gconfx[0],
	include_directories: [root_inc, include_directories('.')],
	link_with: libgconf,
	dependencies: [glib_dep, orbit_dep],
)

gconfd = executable('gconfd-' + major_version,
	'gconf-database.c',
	'gconfd.c',
	c_args: '-DG_LOG_DOMAIN="GConf"',
	dependencies: gconf_dep,
	install: true,
	install_rpath: install_rpath,
	install_dir: libexecdir,
)
gconftool = executable('gconftool-' + major_version,
	'gconftool.c',
	c_args: '-DG_LOG_DOMAIN="GConf"',
	dependencies: [gconf_dep, libxml_dep, popt_dep],
	install: true,
	install_rpath: install_rpath,
)
meson.override_find_program('gconfd-' + major_version, gconfd)
meson.override_find_program('gconftool-' + major_version, gconftool)

if gtk_dep.found()
	executable('gconf-sanity-check-' + major_version,
		'gconf-sanity-check.c',
		c_args: '-DG_LOG_DOMAIN="GConf"',
		dependencies: [gconf_dep, gtk_dep, popt_dep],
		install: true,
		install_rpath: install_rpath,
		install_dir: libexecdir,
	)
endif

configure_file(
	input: 'default.path.in',
	output: 'path',
	configuration: {'EXPANDED_SYSGCONFDIR': gconf_etcdir},
	install_dir: gconf_confdir,
)

meson.override_dependency('gconf-2.0', declare_dependency(
	include_directories: root_inc,
	link_with: libgconf,
	dependencies: [glib_dep, orbit_dep],
	version: meson.project_version(),
))
