manual_dir = datadir / 'gnome/help/gthumb/C'
install_data('C/gthumb.xml', 'C/legal.xml', install_dir: manual_dir)
install_subdir('C/figures', install_dir: manual_dir)
custom_target('gthumb-C.omf',
	input: 'C/gthumb-C.omf',
	output: 'gthumb-C.omf',
	command: [preinstall, manual_dir / 'gthumb.xml', '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: datadir / 'omf/gthumb',
)
