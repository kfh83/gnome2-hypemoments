generic_xml = custom_target('GENERIC.xml',
	input: 'GENERIC.xml.in',
	output: 'GENERIC.xml',
	command: [merge_xml, msgfmt, po_dir, '@INPUT@', '@OUTPUT@'],
	depend_files: po_files,
	install: true,
	install_dir: gp_data_dir / 'printers',
)

pdf_writer_xml = custom_target('PDF-WRITER.xml',
	input: 'PDF-WRITER.xml.in',
	output: 'PDF-WRITER.xml',
	command: [merge_xml, msgfmt, po_dir, '@INPUT@', '@OUTPUT@'],
	depend_files: po_files,
	install: true,
	install_dir: gp_data_dir / 'printers',
)

meta_printer_dir = get_option('metadata-printer') ? gp_data_dir / 'printers' : gp_data_dir / 'printers/uninstalled'
install_data('META.xml', install_dir: meta_printer_dir)
