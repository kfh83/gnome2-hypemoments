executable('network-admin',
	'address-list.c',
	'gst-network-tool.c',
	'transfer.c',
	'network-iface.c',
	'network-iface-ethernet.c',
	'network-iface-wireless.c',
	'network-iface-irlan.c',
	'network-iface-plip.c',
	'network-iface-modem.c',
	'network-iface-isdn.c',
	'ifaces-list.c',
	'callbacks.c',
	'connection.c',
	'hosts.c',
	'location.c',
	'main.c',
	c_args: gst_c_args,
	dependencies: libsetuptool_dep,
	install: true,
	install_rpath: install_rpath,
)

network_desktop_in = configure_file(
	input: 'network.desktop.in.in',
	output: 'network.desktop.in',
	configuration: desktop_conf,
)

i18n.merge_file(
	input: network_desktop_in,
	output: 'network.desktop',
	type: 'desktop',
	po_dir: po_dir,
	install: true,
	install_dir: applicationsdir,
)
