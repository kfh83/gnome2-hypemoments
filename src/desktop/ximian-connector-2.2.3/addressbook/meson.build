libexchangeaddressbook = static_library('exchangeaddressbook',
	[
		'e-book-backend-exchange.c',
		'e-book-backend-exchange-factory.c',
		'e-book-backend-gal.c',
		'e-book-backend-gal-factory.c',
	],
	lib_gen_headers,
	e_shell_marshal[1],
	include_directories: [top_inc, lib_inc, shell_inc, include_directories('../storage')],
	c_args: [
		'-DG_LOG_DOMAIN="e-book-backend-exchange"',
	],
	dependencies: exchange_storage_deps,
)
