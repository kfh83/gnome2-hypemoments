preinstall = find_program('scrollkeeper-preinstall')

foreach language : ['C', 'ro', 'de', 'es', 'eu', 'fr', 'it', 'sv', 'ja', 'ko', 'zh_CN', 'zh_HK', 'zh_TW']
	manual_dir = datadir / 'gnome/help/gedit' / language
	install_data(language / 'gedit.xml', language / 'legal.xml', install_dir: manual_dir)
	install_subdir(language / 'figures', install_dir: manual_dir)
	custom_target(
		input: language / 'gedit-@0@.omf'.format(language),
		output: '@PLAINNAME@',
		command: [preinstall, manual_dir / 'gedit.xml', '@INPUT@', '@OUTPUT@'],
		install: true,
		install_dir: datadir / 'omf/gedit',
	)
endforeach
