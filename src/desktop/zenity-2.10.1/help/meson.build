preinstall = find_program('scrollkeeper-preinstall')

foreach language : ['C', 'sr']
	manual_dir = datadir / 'gnome/help/zenity' / language
	install_data(language / 'zenity.xml', language / 'legal.xml', install_dir: manual_dir)
	install_subdir(language / 'figures', install_dir: manual_dir)
	custom_target(
		input: language / 'zenity-@0@.omf'.format(language),
		output: '@PLAINNAME@',
		command: [preinstall, manual_dir / 'zenity.xml', '@INPUT@', '@OUTPUT@'],
		install: true,
		install_dir: datadir / 'omf/zenity',
	)
endforeach
