preinstall = find_program('scrollkeeper-preinstall')

foreach language : ['C', 'de', 'es', 'eu', 'fr', 'it', 'sv', 'ja', 'ko', 'zh_CN', 'zh_TW']
	manual_dir = datadir / 'gnome/help/eog' / language
	install_data(language / 'eog.xml', language / 'legal.xml', install_dir: manual_dir)
	install_subdir(language / 'figures', install_dir: manual_dir)
	custom_target(
		input: language / 'eog-@0@.omf'.format(language),
		output: '@PLAINNAME@',
		command: [preinstall, manual_dir / 'eog.xml', '@INPUT@', '@OUTPUT@'],
		install: true,
		install_dir: datadir / 'omf/eog',
	)
endforeach
