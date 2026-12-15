test_port = executable(
	'test-port',
	'test-port.c',
	ce_parser_tab[1],
	lr_parser_tab[1],
	include_directories: [root_inc, gcalc_inc],
	c_args: gcalc_c_args,
	link_with: [libgcalc_math, libparser_gen],
	dependencies: gcalc_deps,
)

test('port', test_port, suite: 'gcalctool')
