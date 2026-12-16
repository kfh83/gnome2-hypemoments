subdir('e-map')

executable('time-admin',
	'main.c',
	'tz.c',
	'tz-map.c',
	'timeserv.c',
	'transfer.c',
	c_args: gst_c_args,
	dependencies: [libsetuptool_dep, libemap_dep],
	install: true,
	install_rpath: install_rpath,
)

time_desktop_in = configure_file(
	input: 'time.desktop.in.in',
	output: 'time.desktop.in',
	configuration: desktop_conf,
)

i18n.merge_file(
	input: time_desktop_in,
	output: 'time.desktop',
	type: 'desktop',
	po_dir: po_dir,
	install: true,
	install_dir: applicationsdir,
)
