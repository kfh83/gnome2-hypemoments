manual_dir = datadir / 'gnome/help/system-admin-guide/C'

install_data(
	'system-admin-guide.xml',
	'appendixa.xml',
	'appendixb.xml',
	'fontconfig.xml',
	'gconf.xml',
	'glossary.xml',
	'help.xml',
	'legal.xml',
	'lockdown.xml',
	'menustructure.xml',
	'mimetypes.xml',
	'performance.xml',
	'screensavers.xml',
	'sessions.xml',
	'themes.xml',
	install_dir: manual_dir,
)

omf_files += custom_target('system-admin-guide-C.omf',
	input: 'system-admin-guide-C.omf',
	output: 'system-admin-guide-C.omf',
	command: [preinstall, manual_dir / 'system-admin-guide.xml', '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: datadir / 'omf/gnome2-user-docs',
)
