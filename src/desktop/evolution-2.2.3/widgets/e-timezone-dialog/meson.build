libetimezonedialog = shared_library('etimezonedialog',
	'e-timezone-dialog.c',
	include_directories: [top_inc],
	c_args: [
		'-DEVOLUTION_GLADEDIR="' + gladedir + '"',
		'-DG_LOG_DOMAIN="e-timezone-dialog"',
	],
	dependencies: common_deps,
	override_options: ['b_lundef=false'],
	install: true,
	install_dir: privlibdir,
	install_rpath: install_rpath,
)

install_data('e-timezone-dialog.glade', install_dir: gladedir)
