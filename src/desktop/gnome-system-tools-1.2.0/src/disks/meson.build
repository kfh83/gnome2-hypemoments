executable('disks-admin',
	'main.c',
	'transfer.c',
	'gst-disks-tool.c',
	'disks-storage.c',
	'disks-storage-disk.c',
	'disks-mountable.c',
	'disks-partition.c',
	'disks-storage-cdrom.c',
	'disks-cdrom-disc.c',
	'disks-cdrom-disc-data.c',
	'disks-cdrom-disc-audio.c',
	'disks-cdrom-disc-mixed.c',
	'disks-cdrom-disc-dvd.c',
	'disks-storage-floppy.c',
	'disks-factory-storage.c',
	'disks-gui.c',
	'callbacks.c',
	c_args: gst_c_args,
	dependencies: libsetuptool_dep,
	install: true,
	install_rpath: install_rpath,
)

disks_desktop_in = configure_file(
	input: 'disks.desktop.in.in',
	output: 'disks.desktop.in',
	configuration: desktop_conf,
)

i18n.merge_file(
	input: disks_desktop_in,
	output: 'disks.desktop',
	type: 'desktop',
	po_dir: po_dir,
	install: true,
	install_dir: applicationsdir,
)
