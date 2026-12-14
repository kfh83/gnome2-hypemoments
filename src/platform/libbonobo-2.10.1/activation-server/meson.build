query_parser = custom_target(
	input: 'activation-context-query-parser.y',
	output: ['activation-context-query-parser.c', 'activation-context-query-parser.h'],
	command: [find_program('bison'), '--defines=@OUTPUT1@', '--output=@OUTPUT0@', '@INPUT@'],
)
query_lexer = custom_target(
	input: 'activation-context-query-lexer.l',
	output: 'activation-context-query-lexer.c',
	command: [find_program('flex'), '--outfile=@OUTPUT@', '@INPUT@'],
)

server_args = ['-DG_LOG_DOMAIN="Bonobo-Activation-Server"']
server_deps = [bonobo_dep, cosnaming_dep, name_server_dep, libxml_dep, popt_dep]

activation_server = executable('bonobo-activation-server',
	'activation-context-corba.c',
	'activation-context-query.c',
	'activation-server-corba-extensions.c',
	'activation-server-main.c',
	'object-directory-activate.c',
	'object-directory-config-file.c',
	'object-directory-corba.c',
	'object-directory-load.c',
	query_lexer,
	query_parser,
	c_args: server_args,
	dependencies: server_deps,
	install: true,
	install_rpath: install_rpath,
	install_dir: libexecdir,
)
meson.override_find_program('bonobo-activation-server', activation_server)
executable('activation-client', 'client.c', c_args: server_args, dependencies: server_deps, install: true, install_rpath: install_rpath)
test_performance = executable('test-performance',
	'object-directory-load.c',
	'test-performance.c',
	c_args: server_args,
	dependencies: server_deps,
)
test('performance', test_performance)

server = configure_file(input: 'Bonobo_CosNaming_NamingContext.server.in', output: 'Bonobo_CosNaming_NamingContext.server.in', configuration: paths)
custom_target(
	input: server,
	output: 'Bonobo_CosNaming_NamingContext.server',
	command: merge_server,
	env: {'LC_ALL': 'C.UTF-8'},
	install: true,
	install_dir: serverdir,
)
install_man('bonobo-activation-server.1')
