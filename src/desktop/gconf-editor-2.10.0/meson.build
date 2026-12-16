project('gconf-editor', 'c',
	version: '2.10.0',
	meson_version: '>= 1.3.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'warning_level=2', 'werror=true'],
)

gnome = import('gnome')
i18n = import('i18n')
cc = meson.get_compiler('c')

gettext_package = 'gconf-editor'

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

gconf_dep = dependency('gconf-2.0', version: '>= 2.9.2')
gtk_dep = dependency('gtk+-2.0', version: '>= 2.5.5', include_type: 'system')
libgnome_dep = dependency('libgnome-2.0', version: '>= 1.96.0')
libgnomeui_dep = dependency('libgnomeui-2.0', version: '>= 2.5.4')

gce_deps = [
	gconf_dep,
	gtk_dep,
	libgnome_dep,
	libgnomeui_dep,
]

config = configuration_data()
config.set('ENABLE_NLS', true)
config.set_quoted('GETTEXT_PACKAGE', gettext_package)
config.set_quoted('PACKAGE', 'gconf-editor')
config.set_quoted('VERSION', meson.project_version())
config.set_quoted('GNOMELOCALEDIR', localedir)
config.set_quoted('GCONF_DEFAULTS_SOURCE', 'xml:merged:' + sysconfdir / 'gconf/gconf.xml.defaults')
config.set_quoted('GCONF_MANDATORY_SOURCE', 'xml:merged:' + sysconfdir / 'gconf/gconf.xml.mandatory')
configure_file(output: 'config.h', configuration: config)
root_inc = include_directories('.')

intltool_merge = find_program('intltool-merge')
gconftool = find_program('gconftool-2')
tools_dir = meson.project_source_root() / '../../../tools'
po_dir = meson.current_source_dir() / 'po'

subdir('data')
subdir('src')
subdir('docs')
subdir('po')
subdir('tests')

meson.add_install_script(
	find_program('install-schemas', 'install_schemas.py', dirs: tools_dir),
	gconftool.full_path(), sysconfdir, gce_schemas,
	skip_if_destdir: true,
)
