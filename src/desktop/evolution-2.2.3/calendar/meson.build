install_data('calendar-errors.xml', install_dir: errordir)
install_data('idl/evolution-calendar.idl', install_dir: idldir)

cal_idl = custom_target('evolution-calendar-idl',
	input: 'idl/evolution-calendar.idl',
	output: [
		'evolution-calendar.h',
		'evolution-calendar-common.c',
		'evolution-calendar-skels.c',
		'evolution-calendar-stubs.c',
	],
	command: [
		orbit_idl,
		'-I', meson.current_source_dir() / 'idl',
		'-I', eds_idldir / '../calendar/idl',
		idl_includes,
		'--output-dir=@OUTDIR@',
		'@INPUT@',
	],
)

cal_idl_inc = include_directories('.')

subdir('common')
subdir('gui')
subdir('importers')
