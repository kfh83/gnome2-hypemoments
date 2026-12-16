libecontactprint = static_library('econtactprint',
	[
		'e-contact-print-envelope.c',
		'e-contact-print-style-editor.c',
		'e-contact-print.c',
	],
	include_directories: [top_inc, include_directories('..')],
	c_args: [
		'-DG_LOG_DOMAIN="addressbook-printing"',
		'-DEVOLUTION_GLADEDIR="' + gladedir + '"',
		'-DEVOLUTION_ECPSDIR="' + ecpsdir + '"',
	],
	dependencies: common_deps,
)

install_data('smallbook.ecps', 'medbook.ecps', 'phonelist.ecps', install_dir: ecpsdir)
install_data('e-contact-print.glade', install_dir: gladedir)
