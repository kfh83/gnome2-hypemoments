i18n.merge_file(
	input: 'gthumb.desktop.in',
	output: 'gthumb.desktop',
	type: 'desktop',
	po_dir: po_dir,
	install: true,
	install_dir: datadir / 'applications',
)

install_data('gthumb.applications', install_dir: datadir / 'application-registry')
install_data('gthumb.png', 'gthumb-logo.png', install_dir: datadir / 'pixmaps')
install_man('gthumb.1')

schemadir = sysconfdir / 'gconf/schemas'
custom_target('gthumb.schemas',
	input: 'gthumb.schemas.in',
	output: 'gthumb.schemas',
	command: [merge_xml, msgfmt, po_dir, '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: schemadir,
)
meson.add_install_script(
	install_schemas,
	gconftool.full_path(),
	sysconfdir,
	schemadir / 'gthumb.schemas',
	skip_if_destdir: true,
)

install_data(
	[
		'glade/ftp-client-48.png',
		'glade/gphoto-48.png',
		'glade/volume-mute.png',
		'glade/gthumb.glade',
		'glade/gthumb_camera.glade',
		'glade/gthumb_comments.glade',
		'glade/gthumb_convert.glade',
		'glade/gthumb_crop.glade',
		'glade/gthumb_edit.glade',
		'glade/gthumb_png_exporter.glade',
		'glade/gthumb_preferences.glade',
		'glade/gthumb_print.glade',
		'glade/gthumb_search.glade',
		'glade/gthumb_tools.glade',
		'glade/gthumb_web_exporter.glade',
	],
	install_dir: gladedir,
)

foreach theme : ['BlueStripes', 'Classic', 'ClassicClips', 'Clean', 'NeatRound', 'NeatSquare']
	install_subdir('albumthemes' / theme, install_dir: pkgdatadir / 'albumthemes')
endforeach
