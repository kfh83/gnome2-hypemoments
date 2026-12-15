project('gnome-doc-utils',
	version: '0.2.2',
	meson_version: '>= 1.6.0',
)

fs = import('fs')
i18n = import('i18n')

prefix = get_option('prefix')
datadir = prefix / get_option('datadir')
xsltdir = datadir / 'xml/gnome/xslt'
pkgconfigdir = prefix / get_option('libdir') / 'pkgconfig'

python = import('python').find_installation('python3', modules: ['libxml2'])
xsltproc = find_program('xsltproc')
xmllint = find_program('xmllint')
intltool_merge = find_program('intltool-merge')
dependency('libxml-2.0', version: '>= 2.6.12')
dependency('libxslt', version: '>= 1.1.8')

# Adds the translations to the XML files that the stylesheets read.
merge_command = [intltool_merge, '-x', '-u', '-c', '@PRIVATE_DIR@/cache', meson.current_source_dir() / 'po', '@INPUT@', '@OUTPUT@']
merge_env = {'LC_ALL': 'C'}
po_files = []
foreach language : fs.read('po/LINGUAS').strip().split('\n')
	po_files += files('po' / language + '.po')
endforeach

subdir('xslt')
subdir('xml2po')

configure_file(
	input: 'gnome-doc-utils.pc.in',
	output: 'gnome-doc-utils.pc',
	configuration: {'prefix': prefix, 'datadir': datadir, 'VERSION': meson.project_version()},
	install_dir: pkgconfigdir,
)
meson.override_dependency('gnome-doc-utils', declare_dependency(
	variables: {
		'xmldir': datadir / 'xml',
		'xsltdir': xsltdir,
		'gettext': xsltdir / 'gettext/gettext.xsl',
		'db2html': xsltdir / 'docbook/html/db2html.xsl',
		'db2omf': xsltdir / 'docbook/omf/db2omf.xsl',
		'rngdoc': xsltdir / 'rngdoc/rngdoc.xsl',
		'xsldoc': xsltdir / 'xsldoc/xsldoc.xsl',
		'build_xsltdir': meson.current_build_dir() / 'xslt',
	},
))
install_data('gnome-doc-utils.m4', install_dir: datadir / 'aclocal')
install_data('gnome-doc-utils.make', install_dir: datadir / 'gnome-doc-utils')
configure_file(
	input: 'gnome-doc-prepare.in',
	output: 'gnome-doc-prepare',
	configuration: {
		'configure_input': 'Generated from gnome-doc-prepare.in.',
		'PACKAGE': meson.project_name(),
		'VERSION': meson.project_version(),
		'prefix': prefix,
		'datadir': datadir,
	} + {
		# The program fills these in itself when it writes a new manual.
		'DATE': '@DATE@',
		'DOCUMENT': '@DOCUMENT@',
		'DOMAIN': '@DOMAIN@',
		'SERIESID': '@SERIESID@',
		'USERNAME': '@USERNAME@',
		'YEAR': '@YEAR@',
	},
	install_dir: get_option('bindir'),
	install_mode: 'rwxr-xr-x',
)

# Builds a manual for the components of this tree, as gnome-doc-utils.make does for autotools.
doc_build = configure_file(
	input: 'gnome-doc-build.in',
	output: 'gnome-doc-build',
	configuration: {
		'PYTHON': python.full_path(),
		'XML2PO': xml2po_uninstalled.full_path(),
		'XSLTPROC': xsltproc.full_path(),
		'XMLLINT': xmllint.full_path(),
		'DB2OMF': meson.current_source_dir() / 'xslt/docbook/omf/db2omf.xsl',
		'XSLDOC': meson.current_source_dir() / 'xslt/xsldoc/xsldoc.xsl',
	},
)
meson.override_find_program('gnome-doc-build', find_program(doc_build))
help_dir = datadir / 'gnome/help'
omf_dir = datadir / 'omf'

subdir('doc')
subdir('po')
subdir('tests')
