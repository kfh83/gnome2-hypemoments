doc_build_program = find_program('gnome-doc-build')
preinstall = find_program('scrollkeeper-preinstall')

help_dir = datadir / 'gnome/help'
omf_dir = datadir / 'omf'

custom_target(
	input: ['C/gucharmap.xml', 'C/legal.xml', 'gucharmap.omf.in'],
	output: ['gucharmap', 'gucharmap-C.omf'],
	command: [
		doc_build_program,
		'--module', 'gucharmap',
		'--source', meson.current_source_dir(),
		'--output', '@OUTPUT0@',
		'--omf-output', '@OUTDIR@',
		'--help-dir', help_dir,
		'--omf-dir', omf_dir,
		'--includes', 'legal.xml',
	],
	build_by_default: true,
	install: true,
	install_dir: [help_dir, omf_dir / 'gucharmap'],
)

foreach language : ['de', 'es', 'fr', 'it', 'ja', 'ko', 'sv', 'zh_CN', 'zh_TW']
	manual_dir = help_dir / 'gucharmap' / language
	install_data(language / 'gucharmap.xml', language / 'legal.xml', install_dir: manual_dir)
	install_subdir(language / 'figures', install_dir: manual_dir)
	custom_target(
		input: language / 'gucharmap-@0@.omf'.format(language),
		output: '@PLAINNAME@',
		command: [preinstall, manual_dir / 'gucharmap.xml', '@INPUT@', '@OUTPUT@'],
		install: true,
		install_dir: omf_dir / 'gucharmap',
	)
endforeach
