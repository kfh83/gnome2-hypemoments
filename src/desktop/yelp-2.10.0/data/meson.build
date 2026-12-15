subdir('icons')
subdir('ui')

schemas = custom_target(
	input: 'yelp.schemas.in',
	output: 'yelp.schemas',
	command: [merge_command, '--schemas-style'],
	env: merge_env,
	install: true,
	install_dir: schemadir,
)

man_xml = custom_target(
	input: 'man.xml.in',
	output: 'man.xml',
	command: [merge_xml, msgfmt, meson.project_source_root() / 'po', '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: pkgdatadir,
)

toc_xml = custom_target(
	input: 'toc.xml.in',
	output: 'toc.xml',
	command: [merge_xml, msgfmt, meson.project_source_root() / 'po', '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: pkgdatadir,
)

install_data('scrollkeeper.xml', 'default.css', install_dir: pkgdatadir)
