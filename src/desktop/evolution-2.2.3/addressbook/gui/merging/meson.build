libeabbookmerging = static_library('eabbookmerging',
	[
		'eab-contact-compare.c',
		'eab-contact-merging.c',
	],
	include_directories: [top_inc, include_directories('../..')],
	c_args: [
		'-DG_LOG_DOMAIN="eab-contact-merging"',
		'-DEVOLUTION_GLADEDIR="' + gladedir + '"',
	],
	dependencies: common_deps,
)

install_data(
	'eab-contact-duplicate-detected.glade',
	'eab-contact-commit-duplicate-detected.glade',
	install_dir: gladedir,
)
