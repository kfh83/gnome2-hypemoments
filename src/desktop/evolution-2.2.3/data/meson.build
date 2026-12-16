data_conf = configuration_data()
data_conf.set('BASE_VERSION', base_version)

evo_desktop_in = configure_file(
	input: 'evolution.desktop.in.in',
	output: 'evolution.desktop.in',
	configuration: data_conf,
)

i18n.merge_file(
	input: evo_desktop_in,
	output: 'evolution-' + base_version + '.desktop',
	type: 'desktop',
	po_dir: po_dir,
	install: true,
	install_dir: datadir / 'applications',
)

evo_keys_in = configure_file(
	input: 'evolution.keys.in.in',
	output: 'evolution.keys.in',
	configuration: data_conf,
)

custom_target('evolution.keys',
	input: evo_keys_in,
	output: 'evolution-' + base_version + '.keys',
	command: [intltool_merge, '-k', '-u', '-q', po_dir, '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: datadir / 'mime-info',
)

install_data('evolution.mime',
	rename: 'evolution-' + base_version + '.mime',
	install_dir: datadir / 'mime-info',
)
