project('gcalctool', 'c',
	version: '5.5.42',
	meson_version: '>= 1.3.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'warning_level=2', 'werror=true'],
)

i18n = import('i18n')
cc = meson.get_compiler('c')

gettext_package = 'gcalctool'

prefix = get_option('prefix')
datadir = prefix / get_option('datadir')
libdir = prefix / get_option('libdir')
localedir = prefix / get_option('localedir')
sysconfdir = prefix / get_option('sysconfdir')
install_rpath = prefix in ['/usr', '/usr/local'] ? '' : libdir

add_project_arguments(
	cc.get_supported_arguments('-Wno-unused-parameter'),
	'-fno-strict-aliasing',
	'-DHAVE_CONFIG_H',
	language: 'c',
)

atk_dep = dependency('atk', version: '>= 1.5', include_type: 'system')
gtk_dep = dependency('gtk+-2.0', version: '>= 2.6', include_type: 'system')
libgnome_dep = dependency('libgnome-2.0', version: '>= 2.0.0')
libgnomeui_dep = dependency('libgnomeui-2.0', version: '>= 2.0.0')
gconf_dep = dependency('gconf-2.0', version: '>= 1.1.9')
m_dep = cc.find_library('m', required: false)

gcalc_deps = [
	atk_dep,
	gtk_dep,
	libgnome_dep,
	libgnomeui_dep,
	gconf_dep,
	m_dep,
]

config = configuration_data()
config.set('ENABLE_NLS', true)
config.set_quoted('GETTEXT_PACKAGE', gettext_package)
config.set_quoted('PACKAGE', 'gcalctool')
config.set_quoted('VERSION', meson.project_version())
configure_file(output: 'config.h', configuration: config)
root_inc = include_directories('.')

flex = find_program('flex')
bison = find_program('bison')
gconftool = find_program('gconftool-2')
tools_dir = meson.project_source_root() / '../../../tools'
po_dir = meson.current_source_dir() / 'po'

subdir('gcalctool')
subdir('help')
subdir('po')
subdir('tests')

i18n.merge_file(
	input: 'gcalctool.desktop.in',
	output: 'gcalctool.desktop',
	type: 'desktop',
	po_dir: po_dir,
	install: true,
	install_dir: datadir / 'applications',
)

gcalc_schemas = files('gcalctool.schemas')
install_data(gcalc_schemas, install_dir: sysconfdir / 'gconf/schemas')

meson.add_install_script(
	find_program('install-schemas', 'install_schemas.py', dirs: tools_dir),
	gconftool.full_path(), sysconfdir, gcalc_schemas,
	skip_if_destdir: true,
)
