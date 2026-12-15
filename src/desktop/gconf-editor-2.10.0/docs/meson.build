preinstall = find_program('scrollkeeper-preinstall')

install_man('gconf-editor.1')

manual_dir = datadir / 'gnome/help/gconf-editor/C'
install_data('C/gconf-editor.xml', 'C/legal.xml', install_dir: manual_dir)
install_subdir('C/figures', install_dir: manual_dir)
custom_target(
	input: 'C/gconf-editor-C.omf',
	output: '@PLAINNAME@',
	command: [preinstall, manual_dir / 'gconf-editor.xml', '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: datadir / 'omf/gconf-editor',
)
