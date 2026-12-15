preinstall = find_program('scrollkeeper-preinstall')

foreach language : ['C', 'de', 'es', 'fr', 'it', 'ja', 'ko', 'sv', 'zh_CN', 'zh_HK', 'zh_TW']
	manual_dir = datadir / 'gnome/help/gnome-netstatus' / language
	install_data(language / 'gnome-netstatus.xml', language / 'legal.xml', install_dir: manual_dir)
	custom_target(
		input: language / 'gnome-netstatus-@0@.omf'.format(language),
		output: '@PLAINNAME@',
		command: [preinstall, manual_dir / 'gnome-netstatus.xml', '@INPUT@', '@OUTPUT@'],
		install: true,
		install_dir: datadir / 'omf/gnome-netstatus',
	)
endforeach
