manual = 'writing_scrollkeeper_omf_files'
manual_dir = pkgdatadir / 'doc' / manual / 'C'
install_data(manual / 'C/legal.xml', manual / 'C' / manual + '.xml', install_dir: manual_dir)
custom_target(
	input: manual / 'C' / manual + '-C.omf',
	output: '@PLAINNAME@',
	command: [preinstall, manual_dir / manual + '.xml', '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: omf_dir / 'scrollkeeper',
)
