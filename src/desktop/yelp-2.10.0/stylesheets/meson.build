gdu_xsltdir = gdu_dep.get_variable('xsltdir')
gdu_db2html = gdu_dep.get_variable('db2html')
gdu_db_title = gdu_xsltdir / 'docbook/common/db-title.xsl'

configure_file(
	input: 'db2html.xsl.in',
	output: 'db2html.xsl',
	configuration: {'DB2HTML': gdu_db2html},
	install_dir: pkgdatadir / 'xslt',
)
configure_file(
	input: 'db-title.xsl.in',
	output: 'db-title.xsl',
	configuration: {'DB_TITLE': gdu_db_title},
	install_dir: pkgdatadir / 'xslt',
)
install_data('info2html.xsl', 'man2html.xsl', 'toc2html.xsl', install_dir: pkgdatadir / 'xslt')
