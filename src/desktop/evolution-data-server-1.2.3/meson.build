project('evolution-data-server', 'c',
  version: '1.2.3',
  meson_version: '>= 1.6.0',
  default_options: ['warning_level=2', 'werror=true'],
)

cc = meson.get_compiler('c')
fs = import('fs')
gnome = import('gnome')
i18n = import('i18n')
pkgconfig = import('pkgconfig')

base_version = '1.2'
api_version = base_version
gettext_package = 'evolution-data-server-' + base_version

prefix = get_option('prefix')
bindir = prefix / get_option('bindir')
libexecdir = prefix / get_option('libexecdir')
libdir = prefix / get_option('libdir')
datadir = prefix / get_option('datadir')
includedir = prefix / get_option('includedir')
sysconfdir = prefix / get_option('sysconfdir')

privdatadir = datadir / ('evolution-data-server-' + base_version)
privincludedir = includedir / ('evolution-data-server-' + base_version)
privlibdir = libdir / ('evolution-data-server-' + base_version)
idldir = datadir / 'idl' / ('evolution-data-server-' + base_version)
imagesdir = datadir / 'pixmaps' / ('evolution-data-server-' + base_version)
serverdir = libdir / 'bonobo/servers'
extensiondir = privlibdir / 'extensions'
gladedir = privdatadir / 'glade'
weatherdatadir = privdatadir / 'weather'
camel_providerdir = privlibdir / 'camel-providers'
localedir = datadir / 'locale'
install_rpath = libdir

glib_dep = dependency('glib-2.0')
gobject_dep = dependency('gobject-2.0')
gthread_dep = dependency('gthread-2.0')
gmodule_dep = dependency('gmodule-2.0')
gtk_dep = dependency('gtk+-2.0')
libxml_dep = dependency('libxml-2.0')
orbit_dep = dependency('ORBit-2.0', version: '>= 2.9.8')
gconf_dep = dependency('gconf-2.0')
libbonobo_dep = dependency('libbonobo-2.0', version: '>= 2.4.2')
bonobo_activation_dep = dependency('bonobo-activation-2.0')
libgnome_dep = dependency('libgnome-2.0')
libgnomeui_dep = dependency('libgnomeui-2.0')
gnome_vfs_dep = dependency('gnome-vfs-2.0')
libglade_dep = dependency('libglade-2.0')
libsoup_dep = dependency('libsoup-2.2', version: '>= 2.2.3')
zlib_dep = dependency('zlib')
threads_dep = dependency('threads')
nss_dep = dependency('nss')
nspr_dep = dependency('nspr')
db_dep = cc.find_library('db')
ldap_dep = cc.find_library('ldap')
lber_dep = cc.find_library('lber')
krb5_dep = dependency('krb5-gssapi', required: false)
com_err_dep = cc.find_library('com_err', required: false)
m_dep = cc.find_library('m', required: false)

orbit_idl = find_program('orbit-idl-2')
perl = find_program('perl')
bison = find_program('bison')
flex = find_program('flex')
merge_xml = find_program('merge-xml')

bonobo_idldir = libbonobo_dep.get_variable('idldir')
bonobo_act_idldir = bonobo_activation_dep.get_variable('idldir')
idl_includes = ['-I' + bonobo_idldir, '-I' + bonobo_act_idldir]
idl_includes_str = '-I' + bonobo_idldir + ' -I' + bonobo_act_idldir

gnomeui_serverdir = libgnomeui_dep.get_variable('libgnomeui_serverdir', default_value: libexecdir)

sendmail_prog = find_program('sendmail', dirs: ['/usr/sbin', '/usr/lib'], required: false)
sendmail_path = sendmail_prog.found() ? sendmail_prog.full_path() : '/usr/sbin/sendmail'
system_mail_dir = fs.is_dir('/var/mail') ? '/var/mail' : '/var/spool/mail'

conf = configuration_data()
conf.set_quoted('PACKAGE', 'evolution-data-server')
conf.set_quoted('PACKAGE_NAME', 'evolution-data-server')
conf.set_quoted('PACKAGE_STRING', 'evolution-data-server ' + meson.project_version())
conf.set_quoted('PACKAGE_TARNAME', 'evolution-data-server')
conf.set_quoted('PACKAGE_VERSION', meson.project_version())
conf.set_quoted('VERSION', meson.project_version())
conf.set_quoted('BASE_VERSION', base_version)
conf.set_quoted('INTERFACE_VERSION', base_version)
conf.set_quoted('GETTEXT_PACKAGE', gettext_package)
conf.set_quoted('GNOMEUI_SERVERDIR', gnomeui_serverdir)
conf.set_quoted('SENDMAIL_PATH', sendmail_path)
conf.set_quoted('SYSTEM_MAIL_DIR', system_mail_dir)

conf.set('ENABLE_NLS', 1)
conf.set('ENABLE_THREADS', 1)
conf.set('ENABLE_IPv6', 1)
conf.set('ENABLE_NNTP', 1)
conf.set('ENABLE_SMIME', 1)
conf.set('HAVE_AI_ADDRCONFIG', 1)
conf.set('HAVE_NSS', 1)
conf.set('HAVE_SSL', 1)
conf.set('HAVE_NSPR_H', 1)
conf.set('HAVE_PRIO_H', 1)
conf.set('HAVE_NSS_H', 1)
conf.set('HAVE_SSL_H', 1)
conf.set('HAVE_SMIME_H', 1)
conf.set('HAVE_LDAP', 1)
conf.set('HAVE_LKSTRFTIME', 1)
conf.set('HAVE_TM_GMTOFF', 1)
conf.set('USE_DOT', 1)
conf.set('USE_FCNTL', 1)

if krb5_dep.found()
  conf.set('HAVE_KRB5', 1)
  conf.set('HAVE_MIT_KRB5', 1)
endif
if cc.has_header('et/com_err.h')
  conf.set('HAVE_ET_COM_ERR_H', 1)
endif
if cc.has_header('com_err.h')
  conf.set('HAVE_COM_ERR_H', 1)
endif

foreach hdr : [
  ['alloca.h', 'HAVE_ALLOCA_H'],
  ['dlfcn.h', 'HAVE_DLFCN_H'],
  ['inttypes.h', 'HAVE_INTTYPES_H'],
  ['locale.h', 'HAVE_LOCALE_H'],
  ['memory.h', 'HAVE_MEMORY_H'],
  ['stdint.h', 'HAVE_STDINT_H'],
  ['stdlib.h', 'HAVE_STDLIB_H'],
  ['strings.h', 'HAVE_STRINGS_H'],
  ['string.h', 'HAVE_STRING_H'],
  ['sys/mount.h', 'HAVE_SYS_MOUNT_H'],
  ['sys/param.h', 'HAVE_SYS_PARAM_H'],
  ['sys/statvfs.h', 'HAVE_SYS_STATVFS_H'],
  ['sys/stat.h', 'HAVE_SYS_STAT_H'],
  ['sys/types.h', 'HAVE_SYS_TYPES_H'],
  ['unistd.h', 'HAVE_UNISTD_H'],
]
  if cc.has_header(hdr[0])
    conf.set(hdr[1], 1)
  endif
endforeach

foreach fn : [
  ['bind_textdomain_codeset', 'HAVE_BIND_TEXTDOMAIN_CODESET'],
  ['dcgettext', 'HAVE_DCGETTEXT'],
  ['gethostbyaddr_r', 'HAVE_GETHOSTBYADDR_R'],
  ['gethostbyname_r', 'HAVE_GETHOSTBYNAME_R'],
  ['gettext', 'HAVE_GETTEXT'],
  ['gnu_get_libc_version', 'HAVE_GNU_GET_LIBC_VERSION'],
  ['isblank', 'HAVE_ISBLANK'],
  ['mkdtemp', 'HAVE_MKDTEMP'],
  ['mkstemp', 'HAVE_MKSTEMP'],
  ['statfs', 'HAVE_STATFS'],
  ['statvfs', 'HAVE_STATVFS'],
]
  if cc.has_function(fn[0])
    conf.set(fn[1], 1)
  endif
endforeach

conf.set('HAVE_LC_MESSAGES', 1)
conf.set('STDC_HEADERS', 1)

configure_file(output: 'config.h', configuration: conf)

add_project_arguments(
  '-DHAVE_CONFIG_H',
  '-D_GNU_SOURCE',
  '-DLDAP_DEPRECATED=1',
  '-Wno-unused-parameter',
  language: 'c',
)

root_inc = include_directories('.')

iconv_detect_exe = executable('iconv-detect',
  'iconv-detect.c',
  native: true,
)

iconv_detect_h = custom_target('iconv-detect.h',
  output: 'iconv-detect.h',
  command: [iconv_detect_exe, '@OUTPUT@'],
)

pc_subst = configuration_data()
pc_subst.set('prefix', prefix)
pc_subst.set('exec_prefix', '${prefix}')
pc_subst.set('libdir', libdir)
pc_subst.set('includedir', includedir)
pc_subst.set('datadir', datadir)
pc_subst.set('privlibdir', privlibdir)
pc_subst.set('privincludedir', privincludedir)
pc_subst.set('privdatadir', privdatadir)
pc_subst.set('extensiondir', extensiondir)
pc_subst.set('camel_providerdir', camel_providerdir)
pc_subst.set('idldir', idldir)
pc_subst.set('IDL_INCLUDES', idl_includes_str)
pc_subst.set('VERSION', meson.project_version())
pc_subst.set('LIBBONOBO_REQUIRED', '2.4.2')
pc_subst.set('ORBIT_REQUIRED', '2.9.8')
pc_subst.set('LIBSOUP_REQUIRED', '2.2.3')

configure_file(
  input: 'evolution-data-server.pc.in',
  output: 'evolution-data-server-' + base_version + '.pc',
  configuration: pc_subst,
  install: true,
  install_dir: libdir / 'pkgconfig',
)

eds_pc_dep = declare_dependency(
  variables: {
    'idldir': meson.current_source_dir() / 'src',
  },
)
meson.override_dependency('evolution-data-server-' + base_version, eds_pc_dep)

eds_common_deps = [libxml_dep, libbonobo_dep, libgnome_dep, nspr_dep, threads_dep]
eds_ui_deps = [libxml_dep, libbonobo_dep, libgnome_dep, gtk_dep, libgnomeui_dep, libglade_dep, threads_dep]
eds_book_deps = [libxml_dep, gconf_dep, libbonobo_dep, libgnome_dep, gnome_vfs_dep, threads_dep]
eds_cal_deps = [libxml_dep, gconf_dep, libbonobo_dep, libgnome_dep, gnome_vfs_dep, threads_dep]
eds_camel_deps = [glib_dep, gthread_dep, nss_dep, nspr_dep, zlib_dep, threads_dep]
if krb5_dep.found()
  eds_camel_deps += [krb5_dep, com_err_dep]
endif

subdir('libedataserver')
subdir('servers')
subdir('camel')
subdir('addressbook')
subdir('calendar')
subdir('libedataserverui')
subdir('src')
subdir('art')
subdir('docs')
subdir('po')
subdir('tests')
