project('file-roller', 'c',
	version: '2.10.4',
	meson_version: '>= 1.6.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'warning_level=2', 'werror=true'],
)

gnome = import('gnome')
i18n = import('i18n')
cc = meson.get_compiler('c')

gettext_package = 'file-roller'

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

glib_dep = dependency('glib-2.0', version: '>= 2.6.0', include_type: 'system')
gthread_dep = dependency('gthread-2.0', include_type: 'system')
gtk_dep = dependency('gtk+-2.0', version: '>= 2.6.0', include_type: 'system')
libgnome_dep = dependency('libgnome-2.0', version: '>= 2.6.0', include_type: 'system')
libgnomeui_dep = dependency('libgnomeui-2.0', version: '>= 2.6.0', include_type: 'system')
gnome_vfs_dep = dependency('gnome-vfs-2.0', version: '>= 2.9.0', include_type: 'system')
gnome_vfs_module_dep = dependency('gnome-vfs-module-2.0', include_type: 'system')
libglade_dep = dependency('libglade-2.0', version: '>= 2.4.0', include_type: 'system')
bonobo_activation_dep = dependency('bonobo-activation-2.0', version: '>= 1.0.0', include_type: 'system')
nautilus_ext_dep = dependency('libnautilus-extension', version: '>= 2.9.0', include_type: 'system')

fr_deps = [
	glib_dep,
	gthread_dep,
	gtk_dep,
	libgnome_dep,
	libgnomeui_dep,
	gnome_vfs_dep,
	gnome_vfs_module_dep,
	libglade_dep,
	bonobo_activation_dep,
]

config = configuration_data()
config.set('ENABLE_NLS', true)
config.set_quoted('GETTEXT_PACKAGE', gettext_package)
config.set_quoted('PACKAGE', 'file-roller')
config.set_quoted('VERSION', meson.project_version())
config.set_quoted('LOCALEDIR', localedir)
if cc.has_function('mkdtemp')
	config.set('HAVE_MKDTEMP', 1)
endif
configure_file(output: 'config.h', configuration: config)
root_inc = include_directories('.')

intltool_merge = find_program('intltool-merge')
gconftool = find_program('gconftool-2')
tools_dir = meson.project_source_root() / '../../../tools'
po_dir = meson.current_source_dir() / 'po'

subdir('src')
subdir('component')
subdir('nautilus')
subdir('help')
subdir('po')
subdir('tests')

i18n.merge_file(
	input: 'file-roller.desktop.in',
	output: 'file-roller.desktop',
	type: 'desktop',
	po_dir: po_dir,
	install: true,
	install_dir: datadir / 'applications',
)

install_data('file-roller.png', install_dir: datadir / 'pixmaps')
install_data('file-roller.applications', install_dir: datadir / 'application-registry')
install_data('file-roller.mime', 'file-roller.keys', install_dir: datadir / 'mime-info')

meson.add_install_script(
	find_program('install-schemas', 'install_schemas.py', dirs: tools_dir),
	gconftool.full_path(), sysconfdir, fr_schemas,
	skip_if_destdir: true,
)
