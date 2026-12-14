languages = import('fs').read('../../po/LINGUAS').strip().split('\n')
po_files = []
foreach language : languages
	po_files += '../../po' / language + '.po'
endforeach

templates = custom_target(
	input: 'scrollkeeper_cl.xml.in',
	output: 'Templates',
	command: [python, files('translate_tree.py'), find_program('msgfmt'), '@INPUT@', meson.current_source_dir() / '../../po', '@OUTPUT@'],
	depend_files: po_files,
	install: true,
	install_dir: pkgdatadir,
)
