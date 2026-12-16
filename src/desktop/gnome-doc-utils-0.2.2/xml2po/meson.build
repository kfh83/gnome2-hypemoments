modes_dir = datadir / 'xml2po'
xml2po_configuration = {'PYTHON': python.full_path(), 'VERSION': meson.project_version()}

configure_file(
	input: 'xml2po.py',
	output: 'xml2po',
	configuration: xml2po_configuration + {'MODESDIR': modes_dir},
	install_dir: get_option('bindir'),
	install_mode: 'rwxr-xr-x',
)
# The same program for this build, with the modes of the source folder
xml2po_file = configure_file(
	input: 'xml2po.py',
	output: 'xml2po-uninstalled',
	configuration: xml2po_configuration + {'MODESDIR': meson.current_source_dir() / 'modes'},
)
xml2po_uninstalled = find_program(xml2po_file)
meson.override_find_program('xml2po', xml2po_uninstalled)

install_data('modes/docbook.py', 'modes/empty.py', 'modes/gs.py', install_dir: modes_dir)
custom_target(
	input: 'xml2po.1.xml',
	output: 'xml2po.1',
	command: [find_program('docbook2x-man', 'db2x_docbook2man', 'docbook2man'), '--to-stdout', '@INPUT@'],
	capture: true,
	install: true,
	install_dir: get_option('mandir') / 'man1',
)
configure_file(
	input: 'xml2po.pc.in',
	output: 'xml2po.pc',
	configuration: {'prefix': prefix, 'datadir': datadir, 'VERSION': meson.project_version()},
	install_dir: pkgconfigdir,
)
