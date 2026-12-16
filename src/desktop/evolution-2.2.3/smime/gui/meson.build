libevolution_smime = shared_library('evolution-smime',
	[
		'ca-trust-dialog.c',
		'cert-trust-dialog.c',
		'certificate-manager.c',
		'certificate-viewer.c',
		'e-cert-selector.c',
		'component.c',
	],
	shell_idl[0],
	link_with: [libessmime, libeshell, libeutil, libemiscwidgets],
	include_directories: [top_inc, smime_lib_inc, shell_inc],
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

install_data('smime-ui.glade', install_dir: gladedir)
