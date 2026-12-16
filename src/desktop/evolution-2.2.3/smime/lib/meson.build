smime_marshal = gnome.genmarshal('smime-marshal',
	sources: 'smime-marshal.list',
	prefix: 'smime_marshal',
)

smime_lib_inc = include_directories('.')

libessmime = shared_library('essmime',
	[
		'e-asn1-object.c',
		'e-cert.c',
		'e-cert-trust.c',
		'e-cert-db.c',
		'e-pkcs12.c',
	],
	smime_marshal,
	shell_idl[0],
	link_with: [libeutil],
	include_directories: [top_inc, shell_inc],
	c_args: [
		'-DG_LOG_DOMAIN="evolution-smime"',
		'-DEVOLUTION_DATADIR="' + datadir + '"',
		'-DEVOLUTION_GLADEDIR="' + gladedir + '"',
		'-DEVOLUTION_ETSPECDIR="' + etspecdir + '"',
		'-DEVOLUTION_IMAGESDIR="' + imagesdir + '"',
		'-DEVOLUTION_LOCALEDIR="' + localedir + '"',
		'-DEVOLUTION_UIDIR="' + evolutionuidir + '"',
		'-DPREFIX="' + prefix + '"',
	],
	dependencies: common_deps,
	install: true,
	install_dir: privlibdir,
	install_rpath: install_rpath,
)
