preinstall = find_program('scrollkeeper-preinstall')

foreach language : ['C', 'de', 'es', 'fr', 'it', 'ja', 'ko', 'sv', 'zh_CN', 'zh_HK', 'zh_TW']
	manual_dir = datadir / 'gnome/help/gcalctool' / language
	install_data(language / 'gcalctool.xml', language / 'legal.xml', install_dir: manual_dir)
	install_subdir(language / 'figures', install_dir: manual_dir)
	custom_target(
		input: language / 'gcalctool-@0@.omf'.format(language),
		output: '@PLAINNAME@',
		command: [preinstall, manual_dir / 'gcalctool.xml', '@INPUT@', '@OUTPUT@'],
		install: true,
		install_dir: datadir / 'omf/gcalctool',
	)
endforeach
