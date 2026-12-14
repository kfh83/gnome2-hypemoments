# Programs include these headers as ORBitservices/CosNaming.h, in the build folder as well.
cosnaming = custom_target(
	input: '../CosNaming.idl',
	output: ['CosNaming.h', 'CosNaming-common.c', 'CosNaming-stubs.c', 'CosNaming-skels.c'],
	command: orbit_idl_command + ['@INPUT@', '@OUTPUT@', '--'],
	install: true,
	install_dir: [services_includedir, false, false, false],
)
cosnaming_h = cosnaming[0]
install_headers('CosNaming_impl.h', install_dir: services_includedir)
