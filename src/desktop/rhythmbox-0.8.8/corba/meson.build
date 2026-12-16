corba_inc = include_directories('.')

rb_idl = custom_target('Rhythmbox-idl',
	input: 'Rhythmbox.idl',
	output: [
		'Rhythmbox.h',
		'Rhythmbox-common.c',
		'Rhythmbox-stubs.c',
		'Rhythmbox-skels.c',
	],
	command: [
		orbit_idl,
		'-I', libbonobo_idldir,
		'-I', bonobo_activation_idldir,
		'--output-dir=@OUTDIR@',
		'@INPUT@',
	],
)

rb_idl_h = rb_idl[0]

install_data('Rhythmbox.idl', install_dir: datadir / 'idl')

librbcorba = static_library('rbcorba',
	rb_idl,
	include_directories: [top_inc, corba_inc],
	dependencies: [orbit_dep, libbonobo_dep, bonobo_activation_dep, glib_dep],
	c_args: cc.get_supported_arguments('-Wno-unused-variable', '-Wno-unused-const-variable', '-Wno-sign-compare', '-Wno-missing-field-initializers'),
	override_options: ['werror=false'],
)
