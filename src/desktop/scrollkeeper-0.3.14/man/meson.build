foreach page : [
	'man1/scrollkeeper-config.1',
	'man1/scrollkeeper-gen-seriesid.1',
	'man5/scrollkeeper.conf.5',
	'man7/scrollkeeper.7',
	'man8/scrollkeeper-preinstall.8',
	'man8/scrollkeeper-rebuilddb.8',
	'man8/scrollkeeper-update.8',
]
	install_man(configure_file(
		input: page,
		output: '@PLAINNAME@',
		configuration: {'config_file': config_file, 'log_file': log_file, 'pkglocalstatedir': pkglocalstatedir, 'omf_dirs': omf_dirs},
	))
endforeach
