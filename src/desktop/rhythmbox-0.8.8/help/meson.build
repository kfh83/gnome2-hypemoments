foreach language : ['C', 'ja']
	manual_dir = datadir / 'gnome/help/rhythmbox' / language
	install_data(
		language / 'rhythmbox.xml',
		language / 'authors.xml',
		language / 'fdl-appendix.xml',
		language / 'legal.xml',
		language / 'quick-reference.xml',
		language / 'user-guide.xml',
		install_dir: manual_dir,
	)
	install_subdir(language / 'figures', install_dir: manual_dir)
	custom_target(
		input: language / 'rhythmbox-@0@.omf'.format(language),
		output: '@PLAINNAME@',
		command: [preinstall, manual_dir / 'rhythmbox.xml', '@INPUT@', '@OUTPUT@'],
		install: true,
		install_dir: datadir / 'omf/rhythmbox',
	)
endforeach
