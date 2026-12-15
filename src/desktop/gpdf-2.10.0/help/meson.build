preinstall = find_program('scrollkeeper-preinstall')

foreach language : ['C', 'de', 'es']
	manual_dir = datadir / 'gnome/help/gpdf' / language
	install_data(language / 'gpdf.xml', language / 'legal.xml', install_dir: manual_dir)
	install_subdir(language / 'figures', install_dir: manual_dir)
	custom_target(
		input: language / 'gpdf-@0@.omf'.format(language),
		output: '@PLAINNAME@',
		command: [preinstall, manual_dir / 'gpdf.xml', '@INPUT@', '@OUTPUT@'],
		install: true,
		install_dir: datadir / 'omf/gpdf',
	)
endforeach
