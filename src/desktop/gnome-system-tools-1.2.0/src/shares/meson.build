executable('shares-admin',
	'share-export.c',
	'share-export-smb.c',
	'share-export-nfs.c',
	'table.c',
	'nfs-acl-table.c',
	'transfer.c',
	'callbacks.c',
	'share-settings.c',
	'share-nfs-add-hosts.c',
	'main.c',
	c_args: gst_c_args,
	dependencies: libsetuptool_dep,
	install: true,
	install_rpath: install_rpath,
)

shares_desktop_in = configure_file(
	input: 'shares.desktop.in.in',
	output: 'shares.desktop.in',
	configuration: desktop_conf,
)

i18n.merge_file(
	input: shares_desktop_in,
	output: 'shares.desktop',
	type: 'desktop',
	po_dir: po_dir,
	install: true,
	install_dir: applicationsdir,
)

subdir('nautilus')
