foreach lang : ['C', 'es', 'eu', 'fi', 'ja', 'uk']
	help_dir = datadir / 'gnome/help/epiphany' / lang
	install_data(
		lang / 'epiphany.xml',
		lang / 'legal.xml',
		install_dir: help_dir,
	)
	if run_command('test', '-d', meson.current_source_dir() / lang / 'figures', check: false).returncode() == 0
		install_subdir(lang / 'figures', install_dir: help_dir)
	endif
	custom_target('epiphany-' + lang + '.omf',
		input: lang / ('epiphany-' + lang + '.omf'),
		output: 'epiphany-' + lang + '.omf',
		command: [preinstall, help_dir / 'epiphany.xml', '@INPUT@', '@OUTPUT@'],
		install: true,
		install_dir: datadir / 'omf/epiphany',
	)
endforeach
