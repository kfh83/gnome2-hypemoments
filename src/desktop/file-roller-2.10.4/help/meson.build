preinstall = find_program('scrollkeeper-preinstall')

foreach language : ['C', 'de', 'es', 'fr', 'it', 'ja', 'ko', 'ru', 'sv', 'uk', 'zh_CN', 'zh_HK', 'zh_TW']
	manual_dir = datadir / 'gnome/help/file-roller' / language
	install_data(language / 'file-roller.xml', language / 'legal.xml', install_dir: manual_dir)
	install_subdir(language / 'figures', install_dir: manual_dir)
	custom_target(
		input: language / 'file-roller-@0@.omf'.format(language),
		output: '@PLAINNAME@',
		command: [preinstall, manual_dir / 'file-roller.xml', '@INPUT@', '@OUTPUT@'],
		install: true,
		install_dir: datadir / 'omf/file-roller',
	)
endforeach
