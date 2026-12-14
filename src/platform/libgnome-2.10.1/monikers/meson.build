moniker_extra = shared_module('moniker_extra_2',
	'bonobo-config-bag.c',
	'bonobo-moniker-conf-indirect.c',
	'bonobo-moniker-config.c',
	'bonobo-moniker-extra.c',
	c_args: '-DG_LOG_DOMAIN="libgnome"',
	include_directories: root_inc,
	dependencies: [glib_dep, orbit_dep, gconf_dep, bonobo_dep],
	install: true,
	install_rpath: install_rpath,
	install_dir: monikerdir,
)

server = configure_file(
	input: 'GNOME_Moniker_std.server.in.in',
	output: 'GNOME_Moniker_std.server.in',
	configuration: {'MONIKER_LIBDIR': monikerdir},
)
custom_target(
	input: server,
	output: 'GNOME_Moniker_std.server',
	command: [merge_command, '--ba-style'],
	env: {'LC_ALL': 'C.UTF-8'},
	install: true,
	install_dir: serverdir,
)
