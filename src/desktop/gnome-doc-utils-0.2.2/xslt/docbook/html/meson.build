foreach stylesheet : [
	'db2html-admon.xsl',
	'db2html-autotoc.xsl',
	'db2html-block.xsl',
	'db2html-callout.xsl',
	'db2html-classsynopsis.xsl',
	'db2html-cmdsynopsis.xsl',
	'db2html-css.xsl',
	'db2html-division.xsl',
	'db2html-ebnf.xsl',
	'db2html-funcsynopsis.xsl',
	'db2html-info.xsl',
	'db2html-inline.xsl',
	'db2html-list.xsl',
	'db2html-media.xsl',
	'db2html-qanda.xsl',
	'db2html-refentry.xsl',
	'db2html-suppressed.xsl',
	'db2html-table.xsl',
	'db2html-title.xsl',
	'db2html-xref.xsl',
	'db2html.xsl',
]
	copy = fs.copyfile(stylesheet, install: true, install_dir: xsltdir / 'docbook/html')
	xsldoc_stylesheets += copy
	if stylesheet == 'db2html.xsl'
		db2html = copy
	endif
endforeach
