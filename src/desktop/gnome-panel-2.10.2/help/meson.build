preinstall = find_program('scrollkeeper-preinstall')

foreach folder, manual : {'clock': 'clock', 'fish': 'fish-applet-2', 'window-list': 'window-list', 'workspace-switcher': 'workspace-switcher'}
	foreach language : ['C', 'de', 'es', 'fr', 'it', 'ja', 'ko', 'sv', 'uk', 'zh_CN', 'zh_TW']
		manual_dir = datadir / 'gnome/help' / manual / language
		install_data(language / folder / manual + '.xml', language / folder / 'legal.xml', install_dir: manual_dir)
		install_subdir(language / folder / 'figures', install_dir: manual_dir)
		custom_target(
			input: language / folder / '@0@-@1@.omf'.format(manual, language),
			output: '@PLAINNAME@',
			command: [preinstall, manual_dir / manual + '.xml', '@INPUT@', '@OUTPUT@'],
			install: true,
			install_dir: datadir / 'omf/gnome-panel',
		)
	endforeach
endforeach
