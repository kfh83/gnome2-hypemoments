linc_config = configuration_data({'LINC_SSL_SUPPORT': 0})
subdir('include/linc')

linc_inc = include_directories('src')
linc_args = ['-D_GNU_SOURCE', '-DG_LOG_DOMAIN="linc"']

linc = static_library('linc',
	'src/linc.c',
	'src/linc-compat.c',
	'src/linc-connection.c',
	'src/linc-protocols.c',
	'src/linc-server.c',
	'src/linc-source.c',
	c_args: linc_args,
	include_directories: [root_inc, orbit_inc],
	dependencies: [glib_dep, socket_deps],
	pic: true,
)

executable('linc-cleanup-sockets', 'src/cleanup.c',
	c_args: linc_args,
	include_directories: [root_inc, orbit_inc],
	dependencies: glib_dep,
	install: true,
	install_rpath: install_rpath,
)

test_linc = executable('test-linc', 'test/test-linc.c',
	include_directories: [root_inc, orbit_inc, linc_inc],
	link_with: linc,
	dependencies: [glib_dep, socket_deps],
)
test('linc', test_linc)
