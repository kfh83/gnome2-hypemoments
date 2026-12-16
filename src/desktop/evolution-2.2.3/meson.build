project('evolution', 'c',
	version: '2.2.3',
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
	'-DLDAP_DEPRECATED=1',
	language: 'c',
)

base_version = '2.2'
interface_version = '2.2'
eds_package = '1.2'
gal_package = '2.4'
gtkhtml_package = '3.6'
gettext_package = 'evolution-' + base_version

prefix = get_option('prefix')
bindir = prefix / get_option('bindir')
datadir = prefix / get_option('datadir')
libdir = prefix / get_option('libdir')
libexecdir = prefix / get_option('libexecdir')
includedir = prefix / get_option('includedir')
sysconfdir = prefix / get_option('sysconfdir')
localedir = prefix / get_option('localedir')

privlibdir = libdir / 'evolution' / base_version
privlibexecdir = libexecdir / 'evolution' / base_version
privdatadir = datadir / 'evolution' / base_version
privincludedir = includedir / ('evolution-' + base_version)
componentdir = privlibdir / 'components'
plugindir = privlibdir / 'plugins'
importersdir = privlibdir / 'evolution-addressbook-importers'
idldir = datadir / 'idl' / ('evolution-' + base_version)
serverdir = libdir / 'bonobo/servers'
evolutionuidir = privdatadir / 'ui'
evolutionhelpdir = privdatadir / 'help'
imagesdir = privdatadir / 'images'
soundsdir = privdatadir / 'sounds'
gladedir = privdatadir / 'glade'
etspecdir = privdatadir / 'etspec'
viewsdir = privdatadir / 'views'
errordir = privdatadir / 'errors'
ruledir = privdatadir
ecpsdir = privdatadir / 'ecps'
schemadir = sysconfdir / 'gconf/schemas'
weatherdir = privdatadir / 'weather'
install_rpath = privlibdir + ':' + libdir

glib_dep = dependency('glib-2.0')
gobject_dep = dependency('gobject-2.0')
gthread_dep = dependency('gthread-2.0')
gmodule_dep = dependency('gmodule-2.0')
gio_dep = dependency('gio-2.0')
gtk_dep = dependency('gtk+-2.0')
atk_dep = dependency('atk')
libxml_dep = dependency('libxml-2.0')
gconf_dep = dependency('gconf-2.0')
orbit_dep = dependency('ORBit-2.0')
libbonobo_dep = dependency('libbonobo-2.0')
bonobo_activation_dep = dependency('bonobo-activation-2.0')
libbonoboui_dep = dependency('libbonoboui-2.0')
libgnome_dep = dependency('libgnome-2.0')
libgnomeui_dep = dependency('libgnomeui-2.0')
libgnomecanvas_dep = dependency('libgnomecanvas-2.0')
libglade_dep = dependency('libglade-2.0')
gnome_vfs_dep = dependency('gnome-vfs-2.0')
gnome_vfs_module_dep = dependency('gnome-vfs-module-2.0')
libgnomeprint_dep = dependency('libgnomeprint-2.2')
libgnomeprintui_dep = dependency('libgnomeprintui-2.2')
gal_dep = dependency('gal-' + gal_package)
gtkhtml_dep = dependency('libgtkhtml-' + gtkhtml_package)
libsoup_dep = dependency('libsoup-2.2')
edataserver_dep = dependency('libedataserver-' + eds_package)
edataserverui_dep = dependency('libedataserverui-' + eds_package)
ebook_dep = dependency('libebook-' + eds_package)
ecal_dep = dependency('libecal-' + eds_package)
camel_dep = dependency('camel-' + eds_package)
camel_provider_dep = dependency('camel-provider-' + eds_package)
egroupwise_dep = dependency('libegroupwise-' + eds_package)
eds_pc_dep = dependency('evolution-data-server-' + eds_package)
nss_dep = dependency('nss')
nspr_dep = dependency('nspr')
gst_dep = dependency('gstreamer-1.0')
x11_dep = dependency('x11')
threads_dep = dependency('threads')
m_dep = cc.find_library('m', required: false)
ldap_dep = cc.find_library('ldap', required: false)
lber_dep = cc.find_library('lber', required: false)
resolv_dep = cc.find_library('resolv', required: false)

orbit_idl = find_program('orbit-idl-2')
msgfmt = find_program('msgfmt')
intltool_merge = find_program('intltool-merge')
merge_xml = find_program('merge-xml')
install_schemas = find_program('install-schemas')
gconftool = find_program('gconftool-2')
preinstall = find_program('scrollkeeper-preinstall')
in_folder = find_program('in-folder')
with_display = find_program('with-display')
python3 = find_program('python3')

bonobo_idldir = libbonobo_dep.get_variable(pkgconfig: 'idldir', internal: 'idldir')
bonobo_act_idldir = bonobo_activation_dep.get_variable(pkgconfig: 'idldir', internal: 'idldir')
eds_idldir = eds_pc_dep.get_variable(pkgconfig: 'idldir', internal: 'idldir')
gtkhtml_idldir = gtkhtml_dep.get_variable(
	pkgconfig: 'gtkhtml_datadir',
	internal: 'gtkhtml_idldir',
	default_value: datadir / ('gtkhtml-' + gtkhtml_package),
)
idl_includes = ['-I' + bonobo_idldir, '-I' + bonobo_act_idldir]
idl_includes_str = '-I' + bonobo_idldir + ' -I' + bonobo_act_idldir

cdata = configuration_data()
cdata.set_quoted('BASE_VERSION', base_version)
cdata.set_quoted('INTERFACE_VERSION', interface_version)
cdata.set_quoted('UPGRADE_REVISION', '0')
cdata.set_quoted('DATASERVER_API_VERSION', eds_package)
cdata.set_quoted('DATASERVER_VERSION', edataserver_dep.version())
cdata.set_quoted('GTKHTML_API_VERSION', gtkhtml_package)
cdata.set_quoted('GETTEXT_PACKAGE', gettext_package)
cdata.set_quoted('PACKAGE', meson.project_name())
cdata.set_quoted('PACKAGE_NAME', meson.project_name())
cdata.set_quoted('PACKAGE_TARNAME', meson.project_name())
cdata.set_quoted('PACKAGE_VERSION', meson.project_version())
cdata.set_quoted('PACKAGE_STRING', 'evolution ' + meson.project_version())
cdata.set_quoted('VERSION', meson.project_version())
cdata.set_quoted('SUB_VERSION', '')
cdata.set_quoted('VERSION_COMMENT', '')
cdata.set_quoted('KILL_PROCESS_CMD', '/usr/bin/killall')
cdata.set_quoted('SENDMAIL_PATH', '/usr/sbin/sendmail')
cdata.set_quoted('SYSTEM_MAIL_DIR', '/var/mail')
cdata.set('ENABLE_NLS', 1)
cdata.set('ENABLE_THREADS', 1)
cdata.set('ENABLE_IPv6', 1)
cdata.set('ENABLE_NNTP', 1)
cdata.set('ENABLE_SMIME', 1)
cdata.set('HAVE_NSS', 1)
cdata.set('HAVE_SSL', 1)
cdata.set('HAVE_AI_ADDRCONFIG', 1)
cdata.set('HAVE_BIND_TEXTDOMAIN_CODESET', 1)
cdata.set('HAVE_DCGETTEXT', 1)
cdata.set('HAVE_GETTEXT', 1)
cdata.set('HAVE_LC_MESSAGES', 1)
cdata.set('HAVE_TIMEZONE', 1)
cdata.set('HAVE_TM_GMTOFF', 1)
cdata.set('HAVE_ISBLANK', 1)
cdata.set('HAVE_MKDTEMP', 1)
cdata.set('HAVE_MKSTEMP', 1)
cdata.set('HAVE_STATFS', 1)
cdata.set('HAVE_STATVFS', 1)
cdata.set('HAVE_GETHOSTBYADDR_R', 1)
cdata.set('HAVE_GETHOSTBYNAME_R', 1)
cdata.set('STDC_HEADERS', 1)
cdata.set('USE_FCNTL', 1)
cdata.set('USE_GTKFILECHOOSER', 1)
if ldap_dep.found()
	cdata.set('HAVE_LDAP', 1)
endif
foreach h : [
	'alloca.h', 'com_err.h', 'et/com_err.h', 'dlfcn.h', 'inttypes.h',
	'libgnomeui/gnome-icon-lookup.h', 'libgnomeui/gnome-thumbnail.h',
	'locale.h', 'memory.h', 'stdint.h', 'stdlib.h', 'strings.h',
	'string.h', 'sys/mount.h', 'sys/param.h', 'sys/statvfs.h',
	'sys/stat.h', 'sys/types.h', 'unistd.h',
]
	if cc.has_header(h)
		cdata.set('HAVE_' + h.underscorify().to_upper(), 1)
	endif
endforeach
foreach h : ['nspr.h', 'prio.h']
	if cc.has_header(h, dependencies: nspr_dep)
		cdata.set('HAVE_' + h.underscorify().to_upper(), 1)
	endif
endforeach
foreach h : ['nss.h', 'ssl.h', 'smime.h']
	if cc.has_header(h, dependencies: nss_dep)
		cdata.set('HAVE_' + h.underscorify().to_upper(), 1)
	endif
endforeach

configure_file(output: 'config.h', configuration: cdata)
top_inc = include_directories('.')
po_dir = meson.current_source_dir() / 'po'

common_deps = [
	glib_dep, gobject_dep, gthread_dep, gmodule_dep, gio_dep,
	gtk_dep, atk_dep, libxml_dep, gconf_dep,
	orbit_dep, libbonobo_dep, bonobo_activation_dep, libbonoboui_dep,
	libgnome_dep, libgnomeui_dep, libgnomecanvas_dep, libglade_dep,
	gnome_vfs_dep, gnome_vfs_module_dep,
	libgnomeprint_dep, libgnomeprintui_dep,
	gal_dep, gtkhtml_dep, libsoup_dep,
	edataserver_dep, edataserverui_dep, ebook_dep, ecal_dep,
	camel_dep, camel_provider_dep, egroupwise_dep,
	nss_dep, nspr_dep, x11_dep, threads_dep, m_dep,
]
if ldap_dep.found()
	ldap_deps = [ldap_dep]
	if lber_dep.found()
		ldap_deps += lber_dep
	endif
	if resolv_dep.found()
		ldap_deps += resolv_dep
	endif
else
	ldap_deps = []
endif

server_conf = configuration_data()
server_conf.set('BINDIR', bindir)
server_conf.set('LIBEXECDIR', privlibexecdir)
server_conf.set('COMPONENTDIR', componentdir)
server_conf.set('IMPORTERSDIR', importersdir)
server_conf.set('VERSION', base_version)
server_conf.set('INTERFACE_VERSION', interface_version)

eplug_conf = configuration_data()
eplug_conf.set('PLUGINDIR', plugindir)

subdir('data')
subdir('e-util')
subdir('a11y')
subdir('widgets')
subdir('shell')
subdir('filter')
subdir('smime')
subdir('composer')
subdir('addressbook')
subdir('calendar')
subdir('art')
subdir('mail')
subdir('plugins')
subdir('ui')
subdir('views')
subdir('tools')
subdir('help')
subdir('po')
subdir('tests')

pkgconfig.generate(
	filebase: 'evolution-shell-' + base_version,
	name: 'evolution-shell',
	description: 'libraries needed for Evolution shell components',
	version: meson.project_version(),
	requires: ['libgnome-2.0', 'libgnomeui-2.0', 'libbonoboui-2.0', 'gal-' + gal_package],
	libraries: ['-L${privlibdir}', '-leshell'],
	extra_cflags: ['-I${privincludedir}'],
	variables: [
		'privlibdir=' + privlibdir,
		'privlibexecdir=' + privlibexecdir,
		'privincludedir=' + privincludedir,
		'idldir=' + idldir,
		'componentdir=' + componentdir,
		'evolutionuidir=' + evolutionuidir,
		'imagesdir=' + imagesdir,
		'IDL_INCLUDES=-I ' + idldir + ' ' + idl_includes_str,
	],
)

pkgconfig.generate(
	filebase: 'evolution-plugin-' + base_version,
	name: 'evolution-plugin',
	description: 'libraries needed for Evolution plugin development',
	version: meson.project_version(),
	requires: ['libgnome-2.0', 'libgnomeui-2.0', 'libbonoboui-2.0', 'gal-' + gal_package, 'camel-provider-' + eds_package],
	libraries: ['-L${privlibdir}', '-leutil'],
	extra_cflags: ['-I${privincludedir}'],
	variables: [
		'privlibdir=' + privlibdir,
		'privlibexecdir=' + privlibexecdir,
		'privincludedir=' + privincludedir,
		'plugindir=' + plugindir,
		'errordir=' + errordir,
	],
)

evolution_shell_dep = declare_dependency(
	link_with: [libeshell, libeutil],
	sources: [shell_idl[0]],
	include_directories: [top_inc],
	dependencies: [libgnome_dep, libgnomeui_dep, libbonoboui_dep, gal_dep],
	variables: {
		'privlibdir': privlibdir,
		'privlibexecdir': privlibexecdir,
		'privincludedir': privincludedir,
		'idldir': meson.current_source_dir() / 'shell',
		'componentdir': componentdir,
		'evolutionuidir': evolutionuidir,
		'imagesdir': imagesdir,
		'IDL_INCLUDES': '-I' + (meson.current_source_dir() / 'shell') + ' ' + idl_includes_str,
	},
)
meson.override_dependency('evolution-shell-' + base_version, evolution_shell_dep)

evolution_plugin_dep = declare_dependency(
	link_with: [libeutil],
	include_directories: [top_inc],
	dependencies: [libgnome_dep, libgnomeui_dep, libbonoboui_dep, gal_dep, camel_provider_dep],
	variables: {
		'privlibdir': privlibdir,
		'privlibexecdir': privlibexecdir,
		'privincludedir': privincludedir,
		'plugindir': plugindir,
		'errordir': errordir,
	},
)
meson.override_dependency('evolution-plugin-' + base_version, evolution_plugin_dep)
