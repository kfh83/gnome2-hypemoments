preinstall = find_program('scrollkeeper-preinstall')

foreach language : ['C', 'de', 'es', 'fr', 'it', 'ja', 'ko', 'ro', 'sv', 'uk', 'zh_CN', 'zh_TW']
	manual_dir = datadir / 'gnome/help/gnome-terminal' / language
	install_data(language / 'gnome-terminal.xml', language / 'legal.xml', install_dir: manual_dir)
	install_subdir(language / 'figures', install_dir: manual_dir)
	custom_target(
		input: language / 'gnome-terminal-@0@.omf'.format(language),
		output: '@PLAINNAME@',
		command: [preinstall, manual_dir / 'gnome-terminal.xml', '@INPUT@', '@OUTPUT@'],
		install: true,
		install_dir: datadir / 'omf/gnome-terminal',
	)
endforeach
