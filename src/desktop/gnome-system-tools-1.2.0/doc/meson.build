docs = [
	['boot', 'boot-admin', ['boot-tool.png']],
	['network', 'network-admin', ['network-tool.png']],
	['services', 'services-admin', ['service-properties.png', 'services-tool.png']],
	['time', 'time-admin', ['time-map.png', 'time-servers.png', 'time-tool.png']],
	['users', 'users-admin', ['users-tool.png']],
]

foreach d : docs
	dir = d[0]
	docname = d[1]
	figs = d[2]
	help_dir = datadir / 'gnome/help' / docname / 'C'
	install_data(
		dir / 'C' / (docname + '.xml'),
		dir / 'C' / 'legal.xml',
		install_dir: help_dir,
	)
	fig_files = []
	foreach f : figs
		fig_files += dir / 'C/figures' / f
	endforeach
	install_data(fig_files, install_dir: help_dir / 'figures')
	custom_target(docname + '-C.omf',
		input: dir / 'C' / (docname + '-C.omf'),
		output: docname + '-C.omf',
		command: [preinstall, help_dir / (docname + '.xml'), '@INPUT@', '@OUTPUT@'],
		install: true,
		install_dir: datadir / 'omf' / docname,
	)
endforeach
