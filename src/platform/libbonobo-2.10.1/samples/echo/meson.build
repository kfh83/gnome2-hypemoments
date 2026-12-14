echo_idl = custom_target(
	input: 'Bonobo_Sample_Echo.idl',
	output: ['Bonobo_Sample_Echo.h', 'Bonobo_Sample_Echo-common.c', 'Bonobo_Sample_Echo-skels.c', 'Bonobo_Sample_Echo-stubs.c'],
	command: [orbit_idl, '--output-dir', '@OUTDIR@', idl_inc, '@INPUT@'],
	depend_files: [bonobo_idls, activation_idls],
)
install_data('Bonobo_Sample_Echo.idl', install_dir: datadir / 'idl/bonobo-2.0')

echo_args = ['-DG_LOG_DOMAIN="Echo"']
executable('bonobo-echo-2', 'echo.c', 'main.c', echo_idl,
	c_args: echo_args,
	dependencies: bonobo_dep,
	install: true,
	install_rpath: install_rpath,
	install_dir: samplesdir,
)
executable('echo-client-2', 'echo-client.c', echo_idl,
	c_args: echo_args,
	dependencies: bonobo_dep,
	install: true,
	install_rpath: install_rpath,
)

server = configure_file(input: 'Bonobo_Sample_Echo.server.in', output: 'Bonobo_Sample_Echo.server.in', configuration: paths)
custom_target(
	input: server,
	output: 'Bonobo_Sample_Echo.server',
	command: merge_server,
	env: {'LC_ALL': 'C.UTF-8'},
	install: true,
	install_dir: serverdir,
)
