manual_dir = datadir / 'gnome/help/gnome-access-guide/C'

install_data(
	'gnome-access-guide.xml',
	'legal.xml',
	'accessintro.xml',
	'dtconfig.xml',
	'keynav.xml',
	'preface.xml',
	'themes.xml',
	install_dir: manual_dir,
)

install_subdir('figures', install_dir: manual_dir)

omf_files += custom_target('gnome-access-guide-C.omf',
	input: 'gnome-access-guide-C.omf',
	output: 'gnome-access-guide-C.omf',
	command: [preinstall, manual_dir / 'gnome-access-guide.xml', '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: datadir / 'omf/gnome2-user-docs',
)
