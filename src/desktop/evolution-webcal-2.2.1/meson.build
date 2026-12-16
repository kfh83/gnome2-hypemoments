project('evolution-webcal', 'c',
	version: '2.2.1',
	meson_version: '>= 1.6.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'warning_level=2', 'werror=true'],
)

i18n = import('i18n')
cc = meson.get_compiler('c')

gettext_package = 'evolution-webcal'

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

glib_dep = dependency('glib-2.0', include_type: 'system')
gtk_dep = dependency('gtk+-2.0', version: '>= 2.4', include_type: 'system')
libgnomeui_dep = dependency('libgnomeui-2.0')
libecal_dep = dependency('libecal-1.2', version: '>= 1.1.0')
libsoup_dep = dependency('libsoup-2.2', version: '>= 2.1.8')

install_schemas = find_program('install-schemas')
gconftool = find_program('gconftool-2')

conf = configuration_data()
conf.set_quoted('GETTEXT_PACKAGE', gettext_package)
conf.set_quoted('PACKAGE', 'evolution-webcal')
conf.set_quoted('PACKAGE_NAME', 'evolution-webcal')
conf.set_quoted('PACKAGE_STRING', 'evolution-webcal 2.2.1')
conf.set_quoted('PACKAGE_TARNAME', 'evolution-webcal')
conf.set_quoted('PACKAGE_VERSION', '2.2.1')
conf.set_quoted('VERSION', '2.2.1')
conf.set('ENABLE_NLS', 1)
conf.set('HAVE_BIND_TEXTDOMAIN_CODESET', 1)
conf.set('HAVE_DCGETTEXT', 1)
conf.set('HAVE_GETTEXT', 1)
conf.set('HAVE_LC_MESSAGES', 1)
conf.set('HAVE_LOCALE_H', 1)
conf.set('STDC_HEADERS', 1)

configure_file(output: 'config.h', configuration: conf)

schema_conf = configuration_data()
schema_conf.set('libexecdir', libexecdir)
configure_file(
	input: 'evolution-webcal.schemas.in.in',
	output: 'evolution-webcal.schemas',
	configuration: schema_conf,
	install: true,
	install_dir: sysconfdir / 'gconf/schemas',
)
meson.add_install_script(
	install_schemas,
	gconftool.full_path(),
	sysconfdir,
	sysconfdir / 'gconf/schemas/evolution-webcal.schemas',
	skip_if_destdir: true,
)

top_inc = include_directories('.')

subdir('src')
subdir('po')
subdir('tests')
