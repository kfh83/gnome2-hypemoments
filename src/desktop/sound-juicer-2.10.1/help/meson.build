manual_dir = datadir / 'gnome/help/sound-juicer/C'
install_data(
	'sound-juicer/C/sound-juicer.xml',
	'sound-juicer/C/legal.xml',
	'sound-juicer/C/fdl-appendix.xml',
	install_dir: manual_dir,
)
install_subdir('sound-juicer/C/figures', install_dir: manual_dir)
custom_target('sound-juicer-manual-C.omf',
	input: 'sound-juicer/C/sound-juicer-manual-C.omf',
	output: 'sound-juicer-manual-C.omf',
	command: [preinstall, manual_dir / 'sound-juicer.xml', '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: datadir / 'omf/sound-juicer',
)
