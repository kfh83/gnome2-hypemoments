cal_inc = include_directories('.')

libexchangecalendar = static_library('exchangecalendar',
	[
		'e-cal-backend-exchange.c',
		'e-cal-backend-exchange-calendar.c',
		'e-cal-backend-exchange-tasks.c',
		'e-cal-backend-exchange-factory.c',
		'e2k-cal-query.c',
		'e2k-cal-utils.c',
	],
	lib_gen_headers,
	e_shell_marshal[1],
	include_directories: [top_inc, lib_inc, shell_inc, include_directories('../storage')],
	c_args: [
		'-DG_LOG_DOMAIN="e-cal-backend-exchange"',
	],
	dependencies: exchange_storage_deps,
)
