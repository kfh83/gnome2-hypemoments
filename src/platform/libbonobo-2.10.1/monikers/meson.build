moniker_std = shared_module('moniker_std_2',
	'bonobo-moniker-cache.c',
	'bonobo-moniker-extender-stream.c',
	'bonobo-moniker-ior.c',
	'bonobo-moniker-item.c',
	'bonobo-moniker-new.c',
	'bonobo-moniker-oaf.c',
	'bonobo-moniker-query.c',
	'bonobo-moniker-std.c',
	'bonobo-stream-cache.c',
	c_args: '-DG_LOG_DOMAIN="Bonobo"',
	dependencies: bonobo_dep,
	install: true,
	install_rpath: install_rpath,
	install_dir: monikerdir,
)

server = configure_file(input: 'Bonobo_Moniker_std.server.in', output: 'Bonobo_Moniker_std.server.in', configuration: paths)
custom_target(
	input: server,
	output: 'Bonobo_Moniker_std.server',
	command: merge_server,
	env: {'LC_ALL': 'C.UTF-8'},
	install: true,
	install_dir: serverdir,
)
