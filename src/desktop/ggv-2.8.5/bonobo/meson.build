executable('ggv-postscript-viewer',
	[
		ggv_corba[0],
		'ggv-postscript-view.c',
		'ggv-control.c',
		'ggv-sidebar.c',
		'ggv-document.c',
		'main.c',
	],
	link_with: libgtkgs,
	include_directories: [top_inc, src_inc],
	c_args: ggv_cflags,
	dependencies: ggv_deps,
	install: true,
	install_dir: libexecdir,
	install_rpath: install_rpath,
)

install_data('ggv-postscript-view-ui.xml', 'ggv-control-ui.xml', install_dir: datadir / 'gnome-2.0/ui')

server_conf = configuration_data()
server_conf.set('LIBEXECDIR', libexecdir)
server_in = configure_file(
	input: 'GNOME_GGV.server.in.in',
	output: 'GNOME_GGV.server.in',
	configuration: server_conf,
)

custom_target(
	input: server_in,
	output: 'GNOME_GGV.server',
	command: [merge_xml, msgfmt, meson.project_source_root() / 'po', '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: libdir / 'bonobo/servers',
)
