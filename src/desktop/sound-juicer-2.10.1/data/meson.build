install_data('sound-juicer.png', install_dir: datadir / 'pixmaps')
install_data('sound-juicer.glade', 'orange-slice.png', install_dir: pkgdatadir)

i18n.merge_file(
	input: 'sound-juicer.desktop.in',
	output: 'sound-juicer.desktop',
	type: 'desktop',
	po_dir: po_dir,
	install: true,
	install_dir: datadir / 'applications',
)

schemadir = sysconfdir / 'gconf/schemas'
custom_target('sound-juicer.schemas',
	input: 'sound-juicer.schemas.in',
	output: 'sound-juicer.schemas',
	command: [merge_xml, msgfmt, po_dir, '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: schemadir,
)
meson.add_install_script(
	install_schemas,
	gconftool.full_path(),
	sysconfdir,
	schemadir / 'sound-juicer.schemas',
	skip_if_destdir: true,
)
