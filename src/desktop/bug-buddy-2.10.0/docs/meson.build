doc_build_program = find_program('gnome-doc-build')

help_dir = datadir / 'gnome/help'
omf_dir = datadir / 'omf'

custom_target(
	input: ['C/bug-buddy.xml', 'C/legal.xml', 'bug-buddy.omf.in'],
	output: ['bug-buddy', 'bug-buddy-C.omf'],
	command: [
		doc_build_program,
		'--module', 'bug-buddy',
		'--source', meson.current_source_dir(),
		'--output', '@OUTPUT0@',
		'--omf-output', '@OUTDIR@',
		'--help-dir', help_dir,
		'--omf-dir', omf_dir,
		'--includes', 'legal.xml',
	],
	build_by_default: true,
	install: true,
	install_dir: [help_dir, omf_dir / 'bug-buddy'],
)

install_man('bug-buddy.1')
