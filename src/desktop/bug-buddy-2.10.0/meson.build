project('bug-buddy', 'c',
	version: '2.10.0',
	meson_version: '>= 1.3.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'warning_level=2', 'werror=true'],
)

gnome = import('gnome')
i18n = import('i18n')
cc = meson.get_compiler('c')

gettext_package = 'bug-buddy'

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

gtk_dep = dependency('gtk+-2.0', version: '>= 2.3.6', include_type: 'system')
gdk_pixbuf_dep = dependency('gdk-pixbuf-2.0', version: '>= 2.0.0', include_type: 'system')
gmodule_dep = dependency('gmodule-2.0', version: '>= 2.0.0', include_type: 'system')
libglade_dep = dependency('libglade-2.0', version: '>= 2.0.0', include_type: 'system')
libxml_dep = dependency('libxml-2.0', version: '>= 2.4.6', include_type: 'system')
bonobo_activation_dep = dependency('bonobo-activation-2.0', version: '>= 1.0.0')
gnome_desktop_dep = dependency('gnome-desktop-2.0', version: '>= 2.0.0')
gnome_vfs_dep = dependency('gnome-vfs-2.0', version: '>= 2.0.0')
libbonobo_dep = dependency('libbonobo-2.0', version: '>= 2.0.0')
libgnome_dep = dependency('libgnome-2.0', version: '>= 2.0.0')
libgnomecanvas_dep = dependency('libgnomecanvas-2.0', version: '>= 2.0.0')
libgnome_menu_dep = dependency('libgnome-menu', version: '>= 2.9.1')
libgnomeui_dep = dependency('libgnomeui-2.0', version: '>= 2.5.92')

bug_buddy_deps = [
	bonobo_activation_dep,
	gdk_pixbuf_dep,
	gmodule_dep,
	gnome_desktop_dep,
	gnome_vfs_dep,
	libbonobo_dep,
	libgnome_dep,
	libgnomecanvas_dep,
	libgnome_menu_dep,
	libgnomeui_dep,
	libglade_dep,
	libxml_dep,
	gtk_dep,
]

conf = configuration_data()
conf.set_quoted('GETTEXT_PACKAGE', gettext_package)
conf.set_quoted('GNOMELIBEXECDIR', libexecdir)
conf.set_quoted('PACKAGE', 'bug-buddy')
conf.set_quoted('PACKAGE_NAME', 'bug-buddy')
conf.set_quoted('PACKAGE_STRING', 'bug-buddy 2.10.0')
conf.set_quoted('PACKAGE_TARNAME', 'bug-buddy')
conf.set_quoted('PACKAGE_VERSION', '2.10.0')
conf.set_quoted('VERSION', '2.10.0')
conf.set('ENABLE_NLS', 1)
conf.set('HAVE_BIND_TEXTDOMAIN_CODESET', 1)
conf.set('HAVE_DCGETTEXT', 1)
conf.set('HAVE_GETTEXT', 1)
conf.set('HAVE_LC_MESSAGES', 1)
conf.set('HAVE_LOCALE_H', 1)
conf.set('STDC_HEADERS', 1)

configure_file(output: 'config.h', configuration: conf)
top_inc = include_directories('.')

schemas_file = configure_file(
	input: 'bug-buddy.schemas.in',
	output: 'bug-buddy.schemas',
	copy: true,
	install: true,
	install_dir: sysconfdir / 'gconf/schemas',
)

meson.add_install_script(
	find_program('install-schemas'),
	find_program('gconftool-2').full_path(),
	sysconfdir,
	sysconfdir / 'gconf/schemas/bug-buddy.schemas',
	skip_if_destdir: true,
)

subdir('src')
subdir('bugzilla')
subdir('pixmaps')
subdir('docs')
subdir('po')
subdir('tests')
