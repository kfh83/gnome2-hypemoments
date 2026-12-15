foreach language : ['C', 'de', 'es', 'ru']
	manual_dir = datadir / 'gnome/help/totem' / language
	install_data(language / 'totem.xml', language / 'legal.xml', install_dir: manual_dir)
	install_subdir(language / 'figures', install_dir: manual_dir)
	custom_target(
		input: language / 'totem-@0@.omf'.format(language),
		output: '@PLAINNAME@',
		command: [preinstall, manual_dir / 'totem.xml', '@INPUT@', '@OUTPUT@'],
		install: true,
		install_dir: datadir / 'omf/totem',
	)
endforeach
