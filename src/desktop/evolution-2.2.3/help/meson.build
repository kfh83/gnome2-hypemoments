help_doc = 'evolution-' + base_version
help_c_dir = datadir / 'gnome/help' / help_doc / 'C'

install_data(
	'C/evolution-2.2.xml',
	install_dir: help_c_dir,
)
install_subdir('C/figures',
	install_dir: help_c_dir,
)

custom_target('evolution-C.omf',
	input: 'C/evolution-2.2-C.omf',
	output: 'evolution-2.2-C.omf',
	command: [preinstall, help_c_dir / 'evolution-2.2.xml', '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: datadir / 'omf' / help_doc,
)

install_data('quickref/C/quickref.pdf',
	install_dir: evolutionhelpdir / 'quickref/C',
)
