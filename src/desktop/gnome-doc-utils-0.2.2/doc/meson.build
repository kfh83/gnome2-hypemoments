doc_build_program = find_program('gnome-doc-build')

# The reference of the fragment's variables, from its comments
make_ref = custom_target(
	input: ['gnome-doc-make/gnome-doc-make.awk', meson.project_source_root() / 'gnome-doc-utils.make'],
	output: 'make-ref.xml',
	command: [find_program('awk'), '-f', '@INPUT0@', '@INPUT1@'],
	capture: true,
)

manuals = {
	'gnome-doc-make': {
		'folder': 'gnome-doc-make',
		'includes': ['legal.xml', 'make-ref.xml'],
		'built': [make_ref],
		'xsldoc': [],
	},
	'gnome-doc-xslt': {
		'folder': 'xslt',
		'includes': ['legal.xml', 'translating.xml'],
		'built': [],
		'xsldoc': xsldoc_stylesheets,
	},
}

foreach module, manual : manuals
	source = meson.current_source_dir() / manual['folder']
	c_files = [manual['folder'] / 'C' / module + '.xml']
	foreach name : manual['includes']
		if fs.exists(manual['folder'] / 'C' / name)
			c_files += manual['folder'] / 'C' / name
		endif
	endforeach
	custom_target(
		input: [c_files, manual['folder'] / module + '.omf.in'],
		output: [module, module + '-C.omf'],
		command: [doc_build_program, '--module', module, '--source', source,
			'--output', '@OUTPUT0@', '--omf-output', '@OUTDIR@',
			'--help-dir', help_dir, '--omf-dir', omf_dir,
			'--includes', manual['includes'],
			'--built', manual['built'],
			'--xsldoc', manual['xsldoc'],
		],
		depend_files: [doc_build, xml2po_file, files('../xslt/docbook/common/db-common.xsl', '../xslt/docbook/omf/db2omf.xsl', '../xslt/xsldoc/xsldoc.xsl')],
		build_by_default: true,
		install: true,
		install_dir: [help_dir, omf_dir / module],
	)
endforeach
