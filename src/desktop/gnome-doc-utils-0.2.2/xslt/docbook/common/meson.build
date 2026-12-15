foreach stylesheet : ['db-chunk.xsl', 'db-common.xsl', 'db-label.xsl', 'db-title.xsl', 'db-xref.xsl']
	xsldoc_stylesheets += fs.copyfile(stylesheet, install: true, install_dir: xsltdir / 'docbook/common')
endforeach

db_format_xml = custom_target(
	input: 'db-format.xml.in',
	output: 'db-format.xml',
	command: merge_command,
	env: merge_env,
	depend_files: po_files,
)
db_format_unformatted = custom_target(
	input: db_format_xml,
	output: 'db-format-unformatted.xsl',
	command: [xsltproc, '-o', '@OUTPUT@', format2xsl, '@INPUT@'],
	# The stylesheets read the translations from l10n.xml beside them.
	depends: [gettext_xsl, l10n],
)
xsldoc_stylesheets += custom_target(
	input: db_format_unformatted,
	output: 'db-format.xsl',
	command: [xmllint, '--format', '-o', '@OUTPUT@', '@INPUT@'],
	install: true,
	install_dir: xsltdir / 'docbook/common',
)
