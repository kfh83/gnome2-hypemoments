yelp_idl = custom_target(
	input: 'GNOME_Yelp.idl',
	output: ['GNOME_Yelp.h', 'GNOME_Yelp-common.c', 'GNOME_Yelp-skels.c', 'GNOME_Yelp-stubs.c'],
	command: [orbit_idl, '--output-dir', '@OUTDIR@', idl_args, '@INPUT@'],
)
idl_inc = include_directories('.')
