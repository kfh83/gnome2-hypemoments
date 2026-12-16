project('ximian-connector', 'c',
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

add_project_arguments(
	cc.get_supported_arguments(['-Wno-unused-parameter']),
	'-DHAVE_CONFIG_H',
	'-DLDAP_DEPRECATED=1',
	language: 'c',
)

base_version = '2.2'
eds_package = '1.2'
gettext_package = 'ximian-connector-' + base_version

prefix = get_option('prefix')
bindir = prefix / get_option('bindir')
libdir = prefix / get_option('libdir')
datadir = prefix / get_option('datadir')
sysconfdir = prefix / get_option('sysconfdir')
localedir = prefix / get_option('localedir')

glib_dep = dependency('glib-2.0')
gobject_dep = dependency('gobject-2.0')
gthread_dep = dependency('gthread-2.0')
gmodule_dep = dependency('gmodule-2.0')
gtk_dep = dependency('gtk+-2.0')
libxml_dep = dependency('libxml-2.0')
gconf_dep = dependency('gconf-2.0')
orbit_dep = dependency('ORBit-2.0')
libbonobo_dep = dependency('libbonobo-2.0')
bonobo_activation_dep = dependency('bonobo-activation-2.0')
libbonoboui_dep = dependency('libbonoboui-2.0')
libgnome_dep = dependency('libgnome-2.0')
libgnomeui_dep = dependency('libgnomeui-2.0')
libglade_dep = dependency('libglade-2.0')
libsoup_dep = dependency('libsoup-2.2')
gal_dep = dependency('gal-2.4')
edataserver_dep = dependency('libedataserver-' + eds_package)
edataserverui_dep = dependency('libedataserverui-' + eds_package)
ebook_dep = dependency('libebook-' + eds_package)
edata_book_dep = dependency('libedata-book-' + eds_package)
ecal_dep = dependency('libecal-' + eds_package)
edata_cal_dep = dependency('libedata-cal-' + eds_package)
camel_dep = dependency('camel-' + eds_package)
camel_provider_dep = dependency('camel-provider-' + eds_package)
evo_shell_dep = dependency('evolution-shell-' + base_version)

ldap_dep = cc.find_library('ldap', required: true)
lber_dep = cc.find_library('lber', required: false)
resolv_dep = cc.find_library('resolv', required: false)
krb5_dep = dependency('krb5', required: false)
threads_dep = dependency('threads')
m_dep = cc.find_library('m', required: false)

evo_privlibdir = evo_shell_dep.get_variable('privlibdir', default_value: libdir / ('evolution/' + base_version))
evo_privlibexecdir = evo_shell_dep.get_variable('privlibexecdir', default_value: prefix / get_option('libexecdir') / ('evolution/' + base_version))
evo_imagesdir = evo_shell_dep.get_variable('imagesdir', default_value: datadir / ('evolution/' + base_version + '/images'))
camel_providerdir = camel_provider_dep.get_variable('camel_providerdir', default_value: libdir / ('evolution-data-server-' + eds_package + '/camel-providers'))
serverdir = libdir / 'bonobo/servers'

connector_datadir = datadir / ('ximian-connector/' + base_version)
etspecdir = connector_datadir / 'etspec'
gladedir = connector_datadir / 'glade'
imagesdir = connector_datadir / 'images'
uidir = connector_datadir / 'ui'

install_rpath = evo_privlibdir + ':' + libdir

conf = configuration_data()
conf.set_quoted('PACKAGE', meson.project_name())
conf.set_quoted('VERSION', meson.project_version())
conf.set_quoted('BASE_VERSION', base_version)
conf.set_quoted('EVOLUTION_BASE_VERSION', base_version)
conf.set_quoted('GETTEXT_PACKAGE', gettext_package)
conf.set('ENABLE_NLS', 1)
conf.set('HAVE_GETTEXT', 1)
conf.set('HAVE_DCGETTEXT', 1)
conf.set('HAVE_BIND_TEXTDOMAIN_CODESET', 1)
conf.set('HAVE_LC_MESSAGES', 1)
conf.set('HAVE_LOCALE_H', 1)
conf.set('HAVE_LDAP', 1)
conf.set('E2K_DEBUG', 1)
conf.set('E2K_APPROX_BUILD_TIME', 1117756800)
if krb5_dep.found()
	conf.set('HAVE_MIT_KRB5', 1)
endif
if cc.has_function('ldap_ntlm_bind', dependencies: ldap_dep)
	conf.set('HAVE_LDAP_NTLM_BIND', 1)
endif
foreach h : ['dlfcn.h', 'inttypes.h', 'memory.h', 'stdint.h', 'stdlib.h', 'strings.h', 'string.h', 'sys/stat.h', 'sys/types.h', 'unistd.h']
	if cc.has_header(h)
		conf.set('HAVE_' + h.underscorify().to_upper(), 1)
	endif
endforeach
conf.set('STDC_HEADERS', 1)
configure_file(output: 'config.h', configuration: conf)

top_inc = include_directories('.')
po_dir = meson.current_source_dir() / 'po'
intltool_merge = find_program('intltool-merge')
python3 = find_program('python3')

ldap_deps = [ldap_dep]
if lber_dep.found()
	ldap_deps += lber_dep
endif
if resolv_dep.found()
	ldap_deps += resolv_dep
endif
krb5_deps = krb5_dep.found() ? [krb5_dep] : []

libexchange_deps = [
	glib_dep, gobject_dep, gthread_dep, gmodule_dep, gtk_dep,
	libsoup_dep, evo_shell_dep, edataserver_dep, edataserverui_dep,
	libbonobo_dep, libbonoboui_dep, libgnome_dep, libgnomeui_dep,
	libglade_dep, libxml_dep, gconf_dep, gal_dep,
	threads_dep, m_dep,
] + ldap_deps + krb5_deps

exchange_storage_deps = libexchange_deps + [
	ebook_dep, edata_book_dep, ecal_dep, edata_cal_dep,
	camel_dep, camel_provider_dep,
]

subdir('xntlm')
subdir('lib')
subdir('shell')
subdir('camel')
subdir('mail')
subdir('addressbook')
subdir('calendar')
subdir('storage')
subdir('po')
subdir('tests')
