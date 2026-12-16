project('gok', 'c',
	version: '1.0.10',
	meson_version: '>= 1.3.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'warning_level=2', 'werror=true'],
)

i18n = import('i18n')
pkgconfig = import('pkgconfig')
cc = meson.get_compiler('c')

gettext_package = 'gok'

prefix = get_option('prefix')
bindir = prefix / get_option('bindir')
datadir = prefix / get_option('datadir')
includedir = prefix / get_option('includedir')
libdir = prefix / get_option('libdir')
localedir = prefix / get_option('localedir')
sysconfdir = prefix / get_option('sysconfdir')
pkgdatadir = datadir / 'gok'
install_rpath = prefix in ['/usr', '/usr/local'] ? '' : libdir

add_project_arguments(
	cc.get_supported_arguments('-Wno-unused-parameter'),
	'-fno-strict-aliasing',
	'-DHAVE_CONFIG_H',
	language: 'c',
)

glib_dep = dependency('glib-2.0', include_type: 'system')
gtk_dep = dependency('gtk+-2.0', include_type: 'system')
atk_dep = dependency('atk', include_type: 'system')
gail_dep = dependency('gail', include_type: 'system')
libglade_dep = dependency('libglade-2.0', include_type: 'system')
libxml_dep = dependency('libxml-2.0', include_type: 'system')
x11_dep = dependency('x11', include_type: 'system')
xi_dep = dependency('xi', include_type: 'system')
m_dep = cc.find_library('m', required: false)

gconf_dep = dependency('gconf-2.0')
libbonobo_dep = dependency('libbonobo-2.0')
libgnome_dep = dependency('libgnome-2.0')
libgnomeui_dep = dependency('libgnomeui-2.0')
libwnck_dep = dependency('libwnck-1.0')
cspi_dep = dependency('cspi-1.0')
libspi_dep = dependency('libspi-1.0')
libloginhelper_dep = dependency('libloginhelper-1.0')
gnome_speech_dep = dependency('gnome-speech-1.0')

gok_deps = [
	glib_dep,
	gtk_dep,
	atk_dep,
	gail_dep,
	libglade_dep,
	libxml_dep,
	x11_dep,
	xi_dep,
	gconf_dep,
	libbonobo_dep,
	libgnome_dep,
	libgnomeui_dep,
	libwnck_dep,
	cspi_dep,
	libspi_dep,
	libloginhelper_dep,
	gnome_speech_dep,
	m_dep,
]

intltool_merge = find_program('intltool-merge')
m4 = find_program('m4')
sh = find_program('sh')
preinstall = find_program('scrollkeeper-preinstall')
install_schemas = find_program('install-schemas')
gconftool = find_program('gconftool-2')

conf = configuration_data()
conf.set_quoted('GETTEXT_PACKAGE', gettext_package)
conf.set_quoted('PACKAGE', 'gok')
conf.set_quoted('PACKAGE_NAME', 'gok')
conf.set_quoted('PACKAGE_STRING', 'gok 1.0.10')
conf.set_quoted('PACKAGE_TARNAME', 'gok')
conf.set_quoted('PACKAGE_VERSION', '1.0.10')
conf.set_quoted('VERSION', '1.0.10')
conf.set('CSPI_1_5', 1)
conf.set('ENABLE_NLS', 1)
conf.set('HAVE_BIND_TEXTDOMAIN_CODESET', 1)
conf.set('HAVE_DCGETTEXT', 1)
conf.set('HAVE_FUNC', 1)
conf.set('HAVE_GETTEXT', 1)
conf.set('HAVE_GNU_VARIADIC', 1)
conf.set('HAVE_ISO_C99_VARIADIC', 1)
conf.set('HAVE_LC_MESSAGES', 1)
conf.set('HAVE_LOCALE_H', 1)
conf.set('HAVE_XINPUT', 1)
conf.set('STDC_HEADERS', 1)

configure_file(output: 'config.h', configuration: conf)

i18n.merge_file(
	input: 'gok.desktop.in',
	output: 'gok.desktop',
	type: 'desktop',
	po_dir: 'po',
	install: true,
	install_dir: datadir / 'applications',
)

kbd_files = [
	'main',
	'gok-controls',
	'launcher',
	'text-operations',
	'quit',
	'hide',
	'move-resize',
	'numberpad',
	'valuator',
	'mouse',
]

foreach k : kbd_files
	custom_target('gok-kbd-' + k,
		input: k + '.kbd.in',
		output: k + '.kbd',
		command: [intltool_merge, '-x', '-u', '-q', meson.current_source_dir() / 'po', '@INPUT@', '@OUTPUT@'],
		install: true,
		install_dir: pkgdatadir,
	)
endforeach

xam_files = [
	'direct-selection',
	'automatic-scanning',
	'inverse-scanning',
	'dwell-selection',
	'directed',
	'singlekey-automatic-scanning',
	'singlekey-inverse-scanning',
]

foreach x : xam_files
	custom_target('gok-xam-' + x,
		input: x + '.xml.in',
		output: x + '.xam',
		command: [intltool_merge, '-x', '-u', '-q', meson.current_source_dir() / 'po', '@INPUT@', '@OUTPUT@'],
		install: true,
		install_dir: pkgdatadir,
	)
endforeach

custom_target('Keyboard-kbd',
	input: 'qwerty.kbd',
	output: 'Keyboard.kbd',
	command: [sh, '-c', 'sed "s/qwerty/Keyboard/" "$1"', '--', '@INPUT@'],
	capture: true,
	install: true,
	install_dir: pkgdatadir,
)

install_data('gok.glade2', install_dir: pkgdatadir / 'glade')
install_data(
	'qwerty.kbd',
	'manage.kbd',
	'dictionary.txt',
	'gok.rc',
	'goksound1.wav',
	'goksound2.wav',
	'latched.png',
	'locked.png',
	'empty.png',
	'value-min.png',
	'value-max.png',
	'value-less.png',
	'value-more.png',
	'value-fast-less.png',
	'value-fast-more.png',
	'NW.png',
	'NE.png',
	'SE.png',
	'SW.png',
	'North.png',
	'East.png',
	'South.png',
	'West.png',
	'small-empty.png',
	'gok.png',
	'goklogo.png',
	install_dir: pkgdatadir,
)
install_data('gok.png', install_dir: datadir / 'pixmaps')

custom_target('gok-schemas',
	input: 'gok-with-references.schemas.m4',
	output: 'gok.schemas',
	command: [
		find_program('python3'), '-c',
		'import subprocess, sys; sys.stdout.write(subprocess.check_output(["m4", sys.argv[1]], text=True).replace("$pkgdatadir", sys.argv[2]))',
		'@INPUT@', pkgdatadir,
	],
	capture: true,
	install: true,
	install_dir: sysconfdir / 'gconf/schemas',
)
meson.add_install_script(
	install_schemas,
	gconftool.full_path(),
	sysconfdir,
	sysconfdir / 'gconf/schemas/gok.schemas',
	skip_if_destdir: true,
)

pkgconfig.generate(
	filebase: 'gok-1.0',
	name: 'Gok',
	description: 'GNOME On-screen Keyboard',
	version: meson.project_version(),
	subdirs: 'gok-1.0',
	requires: ['libgnomeui-2.0', 'cspi-1.0', 'libspi-1.0', 'libbonobo-2.0', 'atk', 'gtk+-2.0', 'gail', 'libwnck-1.0'],
	variables: ['idldir=${datadir}/idl/gok-1.0'],
)

manual_dir = datadir / 'gnome/help/gok/C'
install_data('help/gok/C/gok.xml', 'help/gok/C/legal.xml', install_dir: manual_dir)
custom_target('gok-omf-C',
	input: 'help/gok/C/gok-C.omf',
	output: '@PLAINNAME@',
	command: [preinstall, manual_dir / 'gok.xml', '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: datadir / 'omf/gok',
)

top_inc = include_directories('.')

subdir('gok')
subdir('po')
subdir('tests')
