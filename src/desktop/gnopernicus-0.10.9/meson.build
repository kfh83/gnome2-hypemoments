project('gnopernicus', 'c',
	version: '0.10.9',
	meson_version: '>= 1.3.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'warning_level=2', 'werror=true'],
)

i18n = import('i18n')
pkgconfig = import('pkgconfig')
cc = meson.get_compiler('c')

gettext_package = 'gnopernicus'

prefix = get_option('prefix')
datadir = prefix / get_option('datadir')
includedir = prefix / get_option('includedir')
libdir = prefix / get_option('libdir')
libexecdir = prefix / get_option('libexecdir')
localedir = prefix / get_option('localedir')
sysconfdir = prefix / get_option('sysconfdir')
pkglibdir = libdir / 'gnopernicus-1.0'
pkgincludedir = includedir / 'gnopernicus-1.0'
install_rpath = prefix in ['/usr', '/usr/local'] ? pkglibdir : '@0@:@1@'.format(pkglibdir, libdir)

add_project_arguments(
	cc.get_supported_arguments('-Wno-unused-parameter'),
	'-fno-strict-aliasing',
	'-DHAVE_CONFIG_H',
	'-DINET6',
	'-DG_LOG_DOMAIN="gnopernicus"',
	language: 'c',
)

glib_dep = dependency('glib-2.0', include_type: 'system')
gtk_dep = dependency('gtk+-2.0', include_type: 'system')
libglade_dep = dependency('libglade-2.0', include_type: 'system')
libxml_dep = dependency('libxml-2.0', include_type: 'system')
x11_dep = dependency('x11', include_type: 'system')
m_dep = cc.find_library('m', required: false)

gconf_dep = dependency('gconf-2.0')
orbit_dep = dependency('ORBit-2.0')
libbonobo_dep = dependency('libbonobo-2.0')
bonobo_activation_dep = dependency('bonobo-activation-2.0')
libgnome_dep = dependency('libgnome-2.0')
libgnomeui_dep = dependency('libgnomeui-2.0')
cspi_dep = dependency('cspi-1.0')
gnome_speech_dep = dependency('gnome-speech-1.0')
gnome_mag_dep = dependency('gnome-mag-1.0', version: '>= 0.11.7')

gnopernicus_deps = [
	glib_dep,
	gtk_dep,
	libglade_dep,
	libxml_dep,
	x11_dep,
	gconf_dep,
	orbit_dep,
	libbonobo_dep,
	bonobo_activation_dep,
	libgnome_dep,
	libgnomeui_dep,
	cspi_dep,
	gnome_speech_dep,
	gnome_mag_dep,
	m_dep,
]

intltool_merge = find_program('intltool-merge')
preinstall = find_program('scrollkeeper-preinstall')
install_schemas = find_program('install-schemas')
gconftool = find_program('gconftool-2')

conf = configuration_data()
conf.set_quoted('GETTEXT_PACKAGE', gettext_package)
conf.set_quoted('PACKAGE', 'gnopernicus')
conf.set_quoted('PACKAGE_NAME', 'gnopernicus')
conf.set_quoted('PACKAGE_STRING', 'gnopernicus 0.10.9')
conf.set_quoted('PACKAGE_TARNAME', 'gnopernicus')
conf.set_quoted('PACKAGE_VERSION', '0.10.9')
conf.set_quoted('VERSION', '0.10.9')
conf.set('ENABLE_NLS', 1)
conf.set('HAVE_BIND_TEXTDOMAIN_CODESET', 1)
conf.set('HAVE_DCGETTEXT', 1)
conf.set('HAVE_GETTEXT', 1)
conf.set('HAVE_LC_MESSAGES', 1)
conf.set('HAVE_LOCALE_H', 1)
conf.set('STDC_HEADERS', 1)

configure_file(output: 'config.h', configuration: conf)

top_inc = include_directories('.')
srutil_inc = include_directories('srutil')
srconf_inc = include_directories('srconf/libsrconf')
brl_inc = include_directories('braille/libbrl')
srs_inc = include_directories('speech/libsrs')
srlow_inc = include_directories('srlow/libsrlow')
ke_inc = include_directories('kbd_mouse/libke')
mag_inc = include_directories('magnifier/libmag')

libsrutil = shared_library('srutil',
	[
		'srutil/SREvent.c',
		'srutil/util.c',
		'srutil/SRMessages.c',
		'srutil/sru-debug.c',
	],
	include_directories: [top_inc, srutil_inc, srconf_inc],
	dependencies: [glib_dep, gtk_dep, gconf_dep, cspi_dep],
	version: '9.0.0',
	soversion: '9',
	install: true,
	install_dir: pkglibdir,
	install_rpath: install_rpath,
)
install_headers('srutil/SREvent.h', 'srutil/SRMessages.h', 'srutil/util.h', 'srutil/srintl.h', 'srutil/sru-debug.h', subdir: 'gnopernicus-1.0/libsrutil')

libsrconf = shared_library('srconf',
	['srconf/libsrconf/libsrconf.c'],
	link_with: [libsrutil],
	include_directories: [top_inc, srutil_inc, srconf_inc],
	dependencies: [glib_dep, gtk_dep, gconf_dep, libgnome_dep],
	version: '9.0.0',
	soversion: '9',
	install: true,
	install_dir: pkglibdir,
	install_rpath: install_rpath,
)
install_headers('srconf/libsrconf/libsrconf.h', subdir: 'gnopernicus-1.0/libsrconf')

libbrl = shared_library('brl',
	[
		'braille/libbrl/sercomm.c',
		'braille/libbrl/baumbrl.c',
		'braille/libbrl/alvabrl.c',
		'braille/libbrl/braille.c',
		'braille/libbrl/brlxml.c',
		'braille/libbrl/handybrl.c',
		'braille/libbrl/ecobrl.c',
	],
	link_with: [libsrutil, libsrconf],
	include_directories: [top_inc, srutil_inc, srconf_inc, brl_inc],
	c_args: [
		'-DBRAILLE_TRANS_TABLES_DIR="@0@/"'.format(sysconfdir / 'gnopernicus-1.0/translation_tables'),
		'-DTTYNAME0="/dev/ttyS0"',
		'-DTTYNAME1="/dev/ttyS1"',
		'-DTTYNAME2="/dev/ttyS2"',
		'-DTTYNAME3="/dev/ttyS3"',
	],
	dependencies: [glib_dep, gtk_dep, libxml_dep, gconf_dep],
	version: '9.0.0',
	soversion: '9',
	install: true,
	install_dir: pkglibdir,
	install_rpath: install_rpath,
)
install_headers('braille/libbrl/brlxmlapi.h', subdir: 'gnopernicus-1.0/libbrl')

libsrs = shared_library('srs',
	[
		'speech/libsrs/srs-gs.c',
		'speech/libsrs/srs-gs-wrap.c',
		'speech/libsrs/srs-speech.c',
		'speech/libsrs/srs-xml.c',
		'speech/libsrs/spgscb.c',
	],
	link_with: [libsrutil, libsrconf],
	include_directories: [top_inc, srutil_inc, srconf_inc, srs_inc],
	c_args: ['-DSRS_NO_MARKERS_SUPPORTED', '-DSRS_ENABLE_OPTIMIZATION'],
	dependencies: [glib_dep, libxml_dep, gconf_dep, orbit_dep, libbonobo_dep, bonobo_activation_dep, gnome_speech_dep],
	version: '9.0.0',
	soversion: '9',
	install: true,
	install_dir: pkglibdir,
	install_rpath: install_rpath,
)
install_headers('speech/libsrs/srs-xml.h', subdir: 'gnopernicus-1.0/libsrs')

libsrlow = shared_library('srlow',
	[
		'srlow/libsrlow/SRLow.c',
		'srlow/libsrlow/SRObject.c',
		'srlow/libsrlow/screen-review.c',
	],
	link_with: [libsrutil],
	include_directories: [top_inc, srutil_inc, srlow_inc],
	dependencies: [glib_dep, gtk_dep, cspi_dep, libbonobo_dep],
	version: '9.0.0',
	soversion: '9',
	install: true,
	install_dir: pkglibdir,
	install_rpath: install_rpath,
)
install_headers('srlow/libsrlow/SRLow.h', 'srlow/libsrlow/SRObject.h', 'srlow/libsrlow/screen-review.h', subdir: 'gnopernicus-1.0/libsrlow')

libke = shared_library('ke',
	['kbd_mouse/libke/libke.c'],
	link_with: [libsrutil, libsrconf],
	include_directories: [top_inc, srutil_inc, srconf_inc, ke_inc],
	dependencies: [glib_dep, gtk_dep, gconf_dep, cspi_dep, x11_dep],
	version: '9.0.0',
	soversion: '9',
	install: true,
	install_dir: pkglibdir,
	install_rpath: install_rpath,
)
install_headers('kbd_mouse/libke/libke.h', subdir: 'gnopernicus-1.0/libke')

libmag = shared_library('mag',
	[
		'magnifier/libmag/magxml.c',
		'magnifier/libmag/mag.c',
		'magnifier/libmag/mag_ctrl.c',
	],
	link_with: [libsrutil, libsrconf],
	include_directories: [top_inc, srutil_inc, srconf_inc, mag_inc],
	dependencies: [glib_dep, gtk_dep, libxml_dep, gconf_dep, gnome_mag_dep, orbit_dep, libbonobo_dep, bonobo_activation_dep],
	version: '9.0.0',
	soversion: '9',
	install: true,
	install_dir: pkglibdir,
	install_rpath: install_rpath,
)
install_headers('magnifier/libmag/magxmlapi.h', subdir: 'gnopernicus-1.0/libmag')

executable('srcore',
	[
		'srcore/src-speech-in.c',
		'srcore/srmain.c',
		'srcore/srbrl.c',
		'srcore/srspc.c',
		'srcore/srmag.c',
		'srcore/brlinp.c',
		'srcore/srpres.c',
		'srcore/srctrl.c',
	],
	link_with: [libsrs, libsrlow, libsrutil, libbrl, libsrconf, libke, libmag],
	include_directories: [top_inc, srutil_inc, srconf_inc, brl_inc, srs_inc, srlow_inc, ke_inc, mag_inc, include_directories('srcore')],
	c_args: [
		'-DGNOPERNICUSLOCALEDIR="@0@"'.format(localedir),
		'-DBRAILLE_TRANS_TABLES_DIR="@0@/"'.format(sysconfdir / 'gnopernicus-1.0/translation_tables'),
		'-DPRESENTATION_DIR="@0@/"'.format(datadir / 'gnopernicus/presentation'),
		'-DBRLMON_DIR="@0@/"'.format(libexecdir),
		'-DSRS_NO_MARKERS_SUPPORTED',
	],
	dependencies: gnopernicus_deps,
	install: true,
	install_rpath: install_rpath,
)

foreach pres : ['default', 'verbose']
	custom_target('srcore-pres-' + pres,
		input: 'srcore/@0@.xml.in'.format(pres),
		output: '@0@.xml'.format(pres),
		command: [intltool_merge, '-x', '-u', '-q', meson.current_source_dir() / 'po', '@INPUT@', '@OUTPUT@'],
		install: true,
		install_dir: datadir / 'gnopernicus/presentation',
	)
endforeach

executable('gnopernicus',
	[
		'gnopi/gnopi.c',
		'gnopi/gnopiui.c',
		'gnopi/brlconf.c',
		'gnopi/brlui.c',
		'gnopi/kbconf.c',
		'gnopi/kbui.c',
		'gnopi/spconf.c',
		'gnopi/spui.c',
		'gnopi/spdictui.c',
		'gnopi/spvoiceui.c',
		'gnopi/magconf.c',
		'gnopi/magui.c',
		'gnopi/coreconf.c',
		'gnopi/defui.c',
		'gnopi/genui.c',
		'gnopi/cmdmapui.c',
		'gnopi/cmdmapconf.c',
		'gnopi/gnopiconf.c',
		'gnopi/findui.c',
		'gnopi/presui.c',
		'gnopi/presconf.c',
		'gnopi/langui.c',
		'gnopi/scrui.c',
		'gnopi/bmconf.c',
		'gnopi/bmui.c',
	],
	link_with: [libsrutil, libsrconf],
	include_directories: [top_inc, srutil_inc, srlow_inc, srconf_inc, include_directories('gnopi')],
	c_args: [
		'-DGNOPI_GLADEDIR="@0@/"'.format(datadir / 'gnopernicus/glade'),
		'-DDATADIR="@0@"'.format(datadir),
		'-DGNOPERNICUSLOCALEDIR="@0@"'.format(localedir),
		'-DPRESENTATION_DIR="@0@/"'.format(datadir / 'gnopernicus/presentation'),
	],
	dependencies: gnopernicus_deps,
	export_dynamic: true,
	install: true,
	install_rpath: install_rpath,
)

executable('brlmonitor',
	[
		'brlmon/brlmon.c',
		'brlmon/brlmonxml.c',
		'brlmon/brlmonui.c',
	],
	link_with: [libsrutil],
	include_directories: [top_inc, srutil_inc, include_directories('brlmon')],
	c_args: [
		'-DBRLMON_GLADEDIR="@0@/"'.format(datadir / 'gnopernicus/glade'),
		'-DDATADIR="@0@"'.format(datadir),
		'-DGNOPERNICUSLOCALEDIR="@0@"'.format(localedir),
	],
	dependencies: gnopernicus_deps,
	export_dynamic: true,
	install: true,
	install_dir: libexecdir,
	install_rpath: install_rpath,
)

install_data('gnopi/gnopernicus-mag-config', install_dir: get_option('bindir'), install_mode: 'rwxr-xr-x')
install_data('gnopi/de.a2b', 'gnopi/es.a2b', 'gnopi/sv.a2b', 'gnopi/en_US.a2b',
	install_dir: sysconfdir / 'gnopernicus-1.0/translation_tables',
)
install_data('gnopi/gnopernicus.png', install_dir: datadir / 'pixmaps')
install_subdir('gnopi/gnopi_files', install_dir: datadir / 'gnopernicus/glade', strip_directory: false)

i18n.merge_file(
	input: 'gnopi/gnopernicus.desktop.in',
	output: 'gnopernicus.desktop',
	type: 'desktop',
	po_dir: 'po',
	install: true,
	install_dir: datadir / 'applications',
)

foreach s : ['brlmonitor.schemas', 'gnopernicus.schemas', 'remote.schemas']
	install_data('schemas' / s, install_dir: sysconfdir / 'gconf/schemas')
	meson.add_install_script(
		install_schemas,
		gconftool.full_path(),
		sysconfdir,
		sysconfdir / 'gconf/schemas' / s,
		skip_if_destdir: true,
	)
endforeach

foreach doc : ['gnopernicus', 'braille_monitor']
	xml_name = doc == 'gnopernicus' ? 'gnopernicus' : 'brlmonitor'
	foreach lang : ['C', 'es']
		manual_dir = datadir / 'gnome/help' / doc / lang
		install_data('help' / doc / lang / (xml_name + '.xml'), 'help' / doc / lang / 'legal.xml', install_dir: manual_dir)
		custom_target('omf-' + doc + '-' + lang,
			input: 'help' / doc / lang / '@0@-@1@.omf'.format(xml_name, lang),
			output: '@PLAINNAME@',
			command: [preinstall, manual_dir / (xml_name + '.xml'), '@INPUT@', '@OUTPUT@'],
			install: true,
			install_dir: datadir / 'omf' / doc,
		)
	endforeach
endforeach

pkgconfig.generate(
	filebase: 'gnopernicus-1.0',
	name: 'gnopernicus',
	description: 'Accessibility Technology Software',
	version: meson.project_version(),
	subdirs: 'gnopernicus-1.0',
	requires: ['cspi-1.0', 'gtk+-2.0', 'libglade-2.0', 'libgnome-2.0', 'libgnomeui-2.0', 'libxml-2.0'],
	libraries: ['-L${libdir}/gnopernicus-1.0', '-lsrlow', '-lbrl', '-lsrs', '-lke', '-lsrconf', '-lsrutil'],
)

subdir('po')
subdir('tests')
