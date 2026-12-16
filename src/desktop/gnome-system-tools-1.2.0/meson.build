project('gnome-system-tools', 'c',
	version: '1.2.0',
	meson_version: '>= 1.3.0',
	default_options: [
		'c_std=gnu17',
		'warning_level=2',
		'werror=true',
	],
)

cc = meson.get_compiler('c')
i18n = import('i18n')
gnome = import('gnome')
pkgconfig = import('pkgconfig')

add_project_arguments(
	cc.get_supported_arguments([
		'-Wno-unused-parameter',
		'-fno-strict-aliasing',
	]),
	'-DHAVE_CONFIG_H',
	language: 'c',
)

prefix = get_option('prefix')
bindir = prefix / get_option('bindir')
datadir = prefix / get_option('datadir')
libdir = prefix / get_option('libdir')
sysconfdir = prefix / get_option('sysconfdir')
localedir = prefix / get_option('localedir')
pixmapsdir = datadir / 'gnome-system-tools/pixmaps'
interfacesdir = datadir / 'gnome-system-tools/interfaces'
desktop_data_dir = datadir / 'control-center-2.0/capplets'
applicationsdir = datadir / 'applications'
schemadir = sysconfdir / 'gconf/schemas'
install_rpath = libdir

gettext_package = 'gnome-system-tools'

glib_dep = dependency('glib-2.0')
gobject_dep = dependency('gobject-2.0')
gtk_dep = dependency('gtk+-2.0', version: '>= 2.6.0')
libgnomeui_dep = dependency('libgnomeui-2.0', version: '>= 2.9.0')
libglade_dep = dependency('libglade-2.0', version: '>= 2.4.0')
gconf_dep = dependency('gconf-2.0', version: '>= 2.2.0')
libxml_dep = dependency('libxml-2.0')
stb_dep = dependency('system-tools-backends', version: '>= 1.1.92')
nautilus_ext_dep = dependency('libnautilus-extension', version: '>= 2.9.3')

util_dep = cc.find_library('util', required: false)
crypt_dep = cc.find_library('crypt', required: false)
m_dep = cc.find_library('m', required: false)

scriptsdir = stb_dep.get_variable(
	pkgconfig: 'scriptsdir',
	internal: 'scriptsdir',
	default_value: datadir / 'setup-tool-backends/scripts',
)

su_prog = find_program('su', required: false)
ssh_prog = find_program('ssh', required: false)
perl_prog = find_program('perl')
msgfmt = find_program('msgfmt')
merge_xml = find_program('merge-xml')
install_schemas = find_program('install-schemas')
gconftool = find_program('gconftool-2')
preinstall = find_program('scrollkeeper-preinstall')
in_folder = find_program('in-folder')

cdata = configuration_data()
cdata.set_quoted('GETTEXT_PACKAGE', gettext_package)
cdata.set_quoted('PACKAGE', meson.project_name())
cdata.set_quoted('PACKAGE_NAME', meson.project_name())
cdata.set_quoted('PACKAGE_VERSION', meson.project_version())
cdata.set_quoted('VERSION', meson.project_version())
cdata.set_quoted('SU_PATH', su_prog.found() ? su_prog.full_path() : '/bin/su')
cdata.set_quoted('SSH_PATH', ssh_prog.found() ? ssh_prog.full_path() : '')
cdata.set_quoted('SCRIPTS_DIR', scriptsdir)
cdata.set_quoted('PIXMAPS_DIR', pixmapsdir)
cdata.set_quoted('INTERFACES_DIR', interfacesdir)
cdata.set_quoted('FRONTEND_DIR', bindir)
cdata.set_quoted('DESKTOP_DATA_DIR', desktop_data_dir)
cdata.set('ENABLE_NLS', 1)
if cc.has_header('crypt.h')
	cdata.set('HAVE_CRYPT_H', 1)
endif
if cc.has_header('pty.h')
	cdata.set('HAVE_PTY_H', 1)
endif
if cc.has_header('utmp.h')
	cdata.set('HAVE_UTMP_H', 1)
endif

configure_file(output: 'config.h', configuration: cdata)
top_inc = include_directories('.')

gst_deps = [
	glib_dep,
	gobject_dep,
	gtk_dep,
	libgnomeui_dep,
	libglade_dep,
	gconf_dep,
	libxml_dep,
	util_dep,
	crypt_dep,
	m_dep,
]

gst_c_args = [
	'-DDATADIR="' + datadir + '"',
	'-DLIBDIR="' + libdir + '"',
	'-DSYSCONFDIR="' + sysconfdir + '"',
	'-DPREFIX="' + prefix + '"',
	'-DGNOMELOCALEDIR="' + localedir + '"',
]

po_dir = meson.current_source_dir() / 'po'

schema = custom_target('gnome-system-tools.schemas',
	input: 'gnome-system-tools.schemas.in',
	output: 'gnome-system-tools.schemas',
	command: [merge_xml, msgfmt, po_dir, '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: schemadir,
)
meson.add_install_script(
	install_schemas,
	gconftool.full_path(),
	sysconfdir,
	schemadir / 'gnome-system-tools.schemas',
	skip_if_destdir: true,
)

pkgconfig.generate(
	filebase: 'gnome-system-tools',
	name: 'gst',
	description: 'Gnome System Tools',
	version: meson.project_version(),
	variables: [
		'pixmapsdir=' + pixmapsdir,
		'backenddir=' + scriptsdir,
	],
)

subdir('interfaces')
subdir('pixmaps')
subdir('doc')
subdir('src')
subdir('po')
subdir('tests')
