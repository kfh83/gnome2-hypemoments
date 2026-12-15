globals_xml = custom_target('globals.xml',
	input: 'globals.xml.in',
	output: 'globals.xml',
	command: [merge_xml, msgfmt, po_dir, '@INPUT@', '@OUTPUT@'],
	depend_files: po_files,
	install: true,
	install_dir: gp_data_dir,
)

subdir('models')
subdir('printers')
