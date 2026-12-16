mail_inc = include_directories('.')

libexchangemail = static_library('exchangemail',
	[
		'mail-stub.c',
		'mail-stub-listener.c',
		'mail-stub-exchange.c',
		'mail-utils.c',
	],
	lib_gen_headers,
	e_shell_marshal[1],
	include_directories: [top_inc, lib_inc, shell_inc, camel_inc, include_directories('../storage')],
	c_args: [
		'-DG_LOG_DOMAIN="exchange-mail"',
	],
	dependencies: exchange_storage_deps,
)
