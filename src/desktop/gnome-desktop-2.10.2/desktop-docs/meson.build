preinstall = find_program('scrollkeeper-preinstall')

foreach manual : ['fdl', 'gnome-feedback', 'gpl', 'lgpl']
	foreach language : ['C', 'eu']
		manual_dir = datadir / 'gnome/help' / manual / language
		install_data(manual / language / manual + '.xml', install_dir: manual_dir)
		custom_target(
			input: manual / language / '@0@-@1@.omf'.format(manual, language),
			output: '@PLAINNAME@',
			command: [preinstall, manual_dir / manual + '.xml', '@INPUT@', '@OUTPUT@'],
			install: true,
			install_dir: datadir / 'omf/gnome-desktop',
		)
	endforeach
endforeach
