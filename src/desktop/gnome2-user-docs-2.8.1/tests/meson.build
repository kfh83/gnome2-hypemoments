python = import('python').find_installation()
xmllint = find_program('xmllint')
xsltproc = find_program('xsltproc', required: false)
gdu_dep = dependency('gnome-doc-utils', required: false)

test_args = [
	files('check_docs.py'),
	meson.project_source_root(),
	datadir / 'gnome/help',
	xmllint.full_path(),
]

if xsltproc.found() and gdu_dep.found()
	gdu_xsltdir = gdu_dep.get_variable('build_xsltdir', default_value: '')
	if gdu_xsltdir != ''
		test_args += ['--xsltproc', xsltproc.full_path(), '--db2html', gdu_xsltdir / 'docbook/html/db2html.xsl']
	endif
endif

test_args += ['--omf'] + omf_files

test('docs', python,
	args: test_args,
	timeout: 60,
)
