foreach case : ['extract-matches-catalog', 'gs-mode-covers-catalog', 'merge-translates', 'language-from-file-name']
	test('xml2po-' + case, python,
		args: [files('check_xml2po.py'), xml2po_file, meson.project_source_root() / 'xml2po/examples', case],
		suite: 'gnome-doc-utils',
	)
endforeach

foreach case : ['translates-manual', 'figures-fall-back-to-c', 'writes-omf-per-language', 'no-omf-without-template',
		'prefers-built-file', 'writes-stylesheet-pages']
	test('doc-build-' + case, python,
		args: [files('check_doc_build.py'), doc_build, meson.current_source_dir() / 'sample',
			files('../xslt/docbook/utils/ids.xsl'), case],
		suite: 'gnome-doc-utils',
	)
endforeach

test('db2html-formats-by-language', python,
	args: [files('check_db2html.py'), db2html],
	suite: 'gnome-doc-utils',
)
