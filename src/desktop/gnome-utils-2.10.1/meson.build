project('gnome-utils', 'c',
	version: '2.10.1',
	meson_version: '>= 1.3.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'warning_level=2', 'werror=true'],
)

gnome = import('gnome')
i18n = import('i18n')
cc = meson.get_compiler('c')

gettext_package = 'gnome-utils-2.0'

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

gtk_dep = dependency('gtk+-2.0', version: '>= 2.6.0', include_type: 'system')
libglade_dep = dependency('libglade-2.0', version: '>= 2.3.0', include_type: 'system')
popt_dep = dependency('popt', include_type: 'system')
x11_dep = dependency('x11', include_type: 'system')
xext_dep = dependency('xext', include_type: 'system')
ext2fs_dep = dependency('ext2fs', include_type: 'system')
m_dep = cc.find_library('m', required: false)

libgnome_dep = dependency('libgnome-2.0', version: '>= 2.5.0')
libgnomeui_dep = dependency('libgnomeui-2.0', version: '>= 2.5.0')
gnome_vfs_dep = dependency('gnome-vfs-2.0', version: '>= 2.8.4')
gnome_vfs_module_dep = dependency('gnome-vfs-module-2.0', version: '>= 2.8.4')
gnome_desktop_dep = dependency('gnome-desktop-2.0', version: '>= 2.9.91')
libpanelapplet_dep = dependency('libpanelapplet-2.0', version: '>= 2.9.4')
libgnomeprint_dep = dependency('libgnomeprint-2.2', version: '>= 2.8.0')
libgnomeprintui_dep = dependency('libgnomeprintui-2.2', version: '>= 2.8.0')

gnome_utils_deps = [
	gtk_dep,
	libgnome_dep,
	libgnomeui_dep,
	popt_dep,
	m_dep,
]

conf = configuration_data()
conf.set_quoted('GETTEXT_PACKAGE', gettext_package)
conf.set_quoted('PACKAGE', 'gnome-utils')
conf.set_quoted('PACKAGE_NAME', 'gnome-utils')
conf.set_quoted('PACKAGE_STRING', 'gnome-utils 2.10.1')
conf.set_quoted('PACKAGE_TARNAME', 'gnome-utils')
conf.set_quoted('PACKAGE_VERSION', '2.10.1')
conf.set_quoted('VERSION', '2.10.1')
conf.set('ENABLE_IPV6', 1)
conf.set('ENABLE_NLS', 1)
conf.set('HAVE_BIND_TEXTDOMAIN_CODESET', 1)
conf.set('HAVE_DCGETTEXT', 1)
conf.set('HAVE_ET_COM_ERR_H', 1)
conf.set('HAVE_GETCWD', 1)
conf.set('HAVE_GETPAGESIZE', 1)
conf.set('HAVE_GETPGID', 1)
conf.set('HAVE_GETTEXT', 1)
conf.set('HAVE_GETTIMEOFDAY', 1)
conf.set('HAVE_GETWD', 1)
conf.set('HAVE_LC_MESSAGES', 1)
conf.set('HAVE_LIBPOPT', 1)
conf.set('HAVE_LINUX_FD_H', 1)
conf.set('HAVE_LOCALE_H', 1)
conf.set('HAVE_LOGF', 1)
conf.set('HAVE_MMAP', 1)
conf.set('HAVE_PUTENV', 1)
conf.set('HAVE_STRDUP', 1)
conf.set('HAVE_STRFTIME', 1)
conf.set('HAVE_STRFTIME_EXTENSION', 1)
conf.set('HAVE_STRTOUL', 1)
conf.set('HAVE_STRUCT_STAT_ST_RDEV', 1)
conf.set('HAVE_ST_RDEV', 1)
conf.set('HAVE_UNAME', 1)
conf.set('HAVE_X11_EXTENSIONS_SHAPE_H', 1)
conf.set('RETSIGTYPE', 'void')
conf.set('STDC_HEADERS', 1)
conf.set('TIME_WITH_SYS_TIME', 1)

configure_file(output: 'config.h', configuration: conf)
top_inc = include_directories('.')

merge_xml = find_program('merge-xml')
msgfmt = find_program('msgfmt')
preinstall = find_program('scrollkeeper-preinstall')
install_schemas = find_program('install-schemas')
gconftool = find_program('gconftool-2')

subdir('logview')
subdir('gsearchtool')
subdir('gdictsrc')
subdir('gnome-screenshot')
subdir('gfloppy')
subdir('po')
subdir('tests')
