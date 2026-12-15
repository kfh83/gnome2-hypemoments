l10n = custom_target(
	input: 'l10n.xml.in',
	output: 'l10n.xml',
	command: merge_command,
	env: merge_env,
	depend_files: po_files,
	install: true,
	install_dir: xsltdir / 'gettext',
)
gettext_xsl = fs.copyfile('gettext.xsl', install: true, install_dir: xsltdir / 'gettext')
format2xsl = fs.copyfile('format2xsl.xsl', install: true, install_dir: xsltdir / 'gettext')
xsldoc_stylesheets += [format2xsl, gettext_xsl]
