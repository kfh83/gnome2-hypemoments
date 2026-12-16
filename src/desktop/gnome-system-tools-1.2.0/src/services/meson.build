executable('services-admin',
	'main.c',
	'callbacks.c',
	'table.c',
	'transfer.c',
	c_args: gst_c_args,
	dependencies: libsetuptool_dep,
	install: true,
	install_rpath: install_rpath,
)

services_desktop_in = configure_file(
	input: 'services.desktop.in.in',
	output: 'services.desktop.in',
	configuration: desktop_conf,
)

i18n.merge_file(
	input: services_desktop_in,
	output: 'services.desktop',
	type: 'desktop',
	po_dir: po_dir,
	install: true,
	install_dir: applicationsdir,
)
