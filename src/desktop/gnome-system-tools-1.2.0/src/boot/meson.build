executable('boot-admin',
	'main.c',
	'callbacks.c',
	'transfer.c',
	'table.c',
	'boot-settings.c',
	'boot-image.c',
	'boot-druid.c',
	'boot-append-gui.c',
	c_args: gst_c_args,
	dependencies: libsetuptool_dep,
	install: true,
	install_rpath: install_rpath,
)

boot_desktop_in = configure_file(
	input: 'boot.desktop.in.in',
	output: 'boot.desktop.in',
	configuration: desktop_conf,
)

i18n.merge_file(
	input: boot_desktop_in,
	output: 'boot.desktop',
	type: 'desktop',
	po_dir: po_dir,
	install: true,
	install_dir: applicationsdir,
)
