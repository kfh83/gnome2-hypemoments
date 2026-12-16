project('ggv', 'c',
	version: '2.8.5',
	meson_version: '>= 1.6.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'warning_level=2', 'werror=true'],
)

i18n = import('i18n')
cc = meson.get_compiler('c')

gettext_package = 'ggv'

prefix = get_option('prefix')
datadir = prefix / get_option('datadir')
libdir = prefix / get_option('libdir')
libexecdir = prefix / get_option('libexecdir')
localedir = prefix / get_option('localedir')
sysconfdir = prefix / get_option('sysconfdir')
install_rpath = prefix in ['/usr', '/usr/local'] ? '' : libdir

add_project_arguments(
	cc.get_supported_arguments('-Wno-unused-parameter'),
	'-fno-strict-aliasing',
	'-DHAVE_CONFIG_H',
	language: 'c',
)

gtk_dep = dependency('gtk+-2.0', version: '>= 2.4.0', include_type: 'system')
libgnomeui_dep = dependency('libgnomeui-2.0', version: '>= 2.6.0')
libbonobo_dep = dependency('libbonobo-2.0')
bonobo_activation_dep = dependency('bonobo-activation-2.0')
popt_dep = dependency('popt', include_type: 'system')
x11_dep = dependency('x11', include_type: 'system')
m_dep = cc.find_library('m', required: false)

ggv_deps = [
	gtk_dep,
	libgnomeui_dep,
	libbonobo_dep,
	bonobo_activation_dep,
	popt_dep,
	x11_dep,
	m_dep,
]

orbit_idl = find_program('orbit-idl-2')
libbonobo_idl = libbonobo_dep.get_variable('idldir')
bonobo_activation_idl = bonobo_activation_dep.get_variable('idldir')

gs_prog = find_program('gs', required: false)
lpr_prog = find_program('lpr', required: false)

conf = configuration_data()
conf.set_quoted('ALPHA_PARAMS', '-sDEVICE=x11alpha -dNOPLATFONTS')
conf.set_quoted('GETTEXT_PACKAGE', gettext_package)
conf.set_quoted('GS_PATH', gs_prog.found() ? gs_prog.full_path() : '/usr/bin/gs')
conf.set_quoted('LPR_PATH', lpr_prog.found() ? lpr_prog.full_path() : '/usr/bin/lpr')
conf.set_quoted('PACKAGE', 'ggv')
conf.set_quoted('PACKAGE_NAME', 'ggv')
conf.set_quoted('PACKAGE_STRING', 'ggv 2.8.5')
conf.set_quoted('PACKAGE_TARNAME', 'ggv')
conf.set_quoted('PACKAGE_VERSION', '2.8.5')
conf.set_quoted('VERSION', '2.8.5')
conf.set('ENABLE_NLS', 1)
conf.set('HAVE_BIND_TEXTDOMAIN_CODESET', 1)
conf.set('HAVE_DCGETTEXT', 1)
conf.set('HAVE_GETTEXT', 1)
conf.set('HAVE_LC_MESSAGES', 1)
conf.set('HAVE_LOCALE_H', 1)
conf.set('HAVE_PATHS_H', 1)
conf.set('STDC_HEADERS', 1)

configure_file(output: 'config.h', configuration: conf)
top_inc = include_directories('.')

i18n.merge_file(
	input: 'ggv.desktop.in',
	output: 'ggv.desktop',
	type: 'desktop',
	po_dir: 'po',
	install: true,
	install_dir: datadir / 'applications',
)

merge_xml = find_program('merge-xml')
msgfmt = find_program('msgfmt')
custom_target(
	input: 'ggv.schemas.in',
	output: 'ggv.schemas',
	command: [merge_xml, msgfmt, meson.project_source_root() / 'po', '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: sysconfdir / 'gconf/schemas',
)

meson.add_install_script(
	find_program('install-schemas'),
	find_program('gconftool-2').full_path(),
	sysconfdir,
	sysconfdir / 'gconf/schemas/ggv.schemas',
	skip_if_destdir: true,
)

subdir('idl')
subdir('src')
subdir('bonobo')
subdir('pixmaps')
subdir('help')
subdir('po')
subdir('tests')
