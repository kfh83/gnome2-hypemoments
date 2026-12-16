camel_inc = include_directories('.')

libcamelexchange = shared_module('camelexchange',
	[
		'camel-exchange-folder.c',
		'camel-exchange-provider.c',
		'camel-exchange-journal.c',
		'camel-exchange-search.c',
		'camel-exchange-store.c',
		'camel-exchange-summary.c',
		'camel-exchange-transport.c',
		'camel-stub-marshal.c',
		'camel-stub.c',
	],
	lib_gen_headers,
	link_with: [libexchange, libxntlm],
	include_directories: [top_inc, xntlm_inc, lib_inc, camel_inc],
	c_args: [
		'-DCONNECTOR_LOCALEDIR="' + localedir + '"',
		'-DG_LOG_DOMAIN="camel-exchange-provider"',
	],
	dependencies: exchange_storage_deps,
	install: true,
	install_dir: camel_providerdir,
	install_rpath: install_rpath,
)

install_data('libcamelexchange.urls', install_dir: camel_providerdir)
