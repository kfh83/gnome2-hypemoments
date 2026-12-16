project('gnome-vfs', 'c',
	version: '2.10.1',
	meson_version: '>= 1.6.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'warning_level=2', 'werror=true'],
)

gnome = import('gnome')
i18n = import('i18n')
python = import('python').find_installation()
cc = meson.get_compiler('c')

gettext_package = 'gnome-vfs-2.0'

prefix = get_option('prefix')
datadir = prefix / get_option('datadir')
includedir = prefix / get_option('includedir')
libdir = prefix / get_option('libdir')
# Installed files in a private prefix name the folder of their libraries, which the dynamic linker doesn't search.
install_rpath = prefix in ['/usr', '/usr/local'] ? '' : libdir
libexecdir = prefix / get_option('libexecdir')
localedir = prefix / get_option('localedir')
sysconfdir = prefix / get_option('sysconfdir')
serverdir = libdir / 'bonobo/servers'
monikerdir = libdir / 'bonobo/monikers'
modulesdir = libdir / 'gnome-vfs-2.0/modules'
modulesconfdir = sysconfdir / 'gnome-vfs-2.0/modules'

add_project_arguments(
	cc.get_supported_arguments('-Wmissing-declarations', '-Wmissing-prototypes', '-Wno-unused-parameter'),
	'-fno-strict-aliasing',
	'-DHAVE_CONFIG_H',
	'-D_GNU_SOURCE',
	# The header for module writers refuses to compile without it.
	'-D_LARGEFILE64_SOURCE',
	language: 'c',
)

glib_dep = [
	dependency('glib-2.0', version: '>= 2.68'),
	dependency('gobject-2.0'),
	dependency('gmodule-2.0'),
	dependency('gio-unix-2.0'),
]
gconf_dep = dependency('gconf-2.0', version: '>= 1.1.1')
activation_dep = dependency('bonobo-activation-2.0', version: '>= 1.0.0')
bonobo_dep = dependency('libbonobo-2.0', version: '>= 2.0.0')
orbit_dep = dependency('ORBit-2.0', version: '>= 2.9.0')
libxml_dep = dependency('libxml-2.0', version: '>= 2.6.0')
dependency('gnome-mime-data-2.0')
popt_dep = dependency('popt')
zlib_dep = dependency('zlib')
bzip2_dep = dependency('bzip2')
resolv_dep = cc.find_library('resolv', required: false)
openssl_dep = dependency('openssl', version: '>= 1.1.1', required: get_option('openssl'))
gssapi_dep = dependency('krb5-gssapi', required: get_option('gssapi'))
smbclient_dep = dependency('smbclient', required: get_option('samba'))
cdda_in_subdir = cc.has_header('cdda/cdda_interface.h') and not cc.has_header('cdda_interface.h')
cdda_iface_hdr = cdda_in_subdir ? 'cdda/cdda_interface.h' : 'cdda_interface.h'
cdda_paranoia_hdr = cdda_in_subdir ? 'cdda/cdda_paranoia.h' : 'cdda_paranoia.h'
cdda_dep = [
	cc.find_library('cdda_interface', has_headers: cdda_iface_hdr, required: get_option('cdda')),
	cc.find_library('cdda_paranoia', has_headers: cdda_paranoia_hdr, required: get_option('cdda')),
]
orbit_idl = find_program('orbit-idl-2')
intltool_merge = find_program('intltool-merge')
udisks2_dep = dependency('udisks2', required: get_option('udisks2'))
avahi_dep = [
	dependency('avahi-client', required: get_option('avahi')),
	dependency('avahi-glib', required: get_option('avahi')),
]
ssh = find_program('ssh', required: false)

config = configuration_data()
config.set('ENABLE_NLS', true)
config.set('ENABLE_IPV6', get_option('ipv6') ? 1 : false)
config.set('HAVE_OPENSSL', openssl_dep.found() ? 1 : false)
config.set('HAVE_AVAHI', avahi_dep[0].found() and avahi_dep[1].found() ? 1 : false)
config.set('HAVE_UDISKS2', udisks2_dep.found() ? 1 : false)
config.set('HAVE_CDDA_SUBDIR', cdda_in_subdir ? 1 : false)
config.set('HAVE_LIBXML', true)
config.set('USE_DAV_LOCKS', true)
config.set('NEON_SSL', true)
config.set('NEON_ZLIB', true)
config.set('NEON_VERSION_MAJOR', 0)
config.set('NEON_VERSION_MINOR', 24)
config.set_quoted('NEON_VERSION', '0.24.7')
config.set_quoted('NE_FMT_SIZE_T', 'zu')
config.set_quoted('NE_FMT_SSIZE_T', 'zd')
config.set_quoted('NE_FMT_OFF_T', cc.sizeof('long') == 8 ? 'ld' : 'lld')
config.set_quoted('GETTEXT_PACKAGE', gettext_package)
config.set_quoted('PACKAGE', meson.project_name())
config.set_quoted('VERSION', meson.project_version())
if host_machine.endian() == 'big'
	config.set('WORDS_BIGENDIAN', 1)
endif

foreach header : [
	'errno.h',
	'fstab.h',
	'libgen.h',
	'limits.h',
	'mntent.h',
	'poll.h',
	'stdlib.h',
	'string.h',
	'strings.h',
	'stropts.h',
	'sys/cdio.h',
	'sys/mntctl.h',
	'sys/mnttab.h',
	'sys/mount.h',
	'sys/param.h',
	'sys/poll.h',
	'sys/statvfs.h',
	'sys/sysctl.h',
	'sys/time.h',
	'sys/un.h',
	'sys/vfs.h',
	'sys/vfstab.h',
	'sys/vmount.h',
	'termios.h',
	'unistd.h',
	'wctype.h',
]
	config.set('HAVE_' + header.underscorify().to_upper(), cc.has_header(header) ? 1 : false)
endforeach
foreach function : [
	'endmntent',
	'getaddrinfo',
	'getdtablesize',
	'getmntinfo',
	'getpt',
	'grantpt',
	'hasmntopt',
	'inet_ntop',
	'inet_pton',
	'mbrtowc',
	'poll',
	'posix_fadvise',
	'posix_openpt',
	'ptsname',
	'ptsname_r',
	'setegid',
	'seteuid',
	'setmntent',
	'setresgid',
	'setresuid',
	'setvbuf',
	'socketpair',
	'statvfs',
	'stpcpy',
	'strerror_r',
	'sysctlbyname',
	'unlockpt',
]
	config.set('HAVE_' + function.to_upper(), cc.has_function(function) ? 1 : false)
endforeach
config.set('USE_GETADDRINFO', config.get('HAVE_GETADDRINFO'))
config.set('HAVE_AI_ADDRCONFIG', cc.has_header_symbol('netdb.h', 'AI_ADDRCONFIG'))
config.set('HAVE_RES_NINIT', cc.has_function('res_ninit', prefix: '#include <resolv.h>', dependencies: resolv_dep))
config.set('HAVE_STRUCT_TM_TM_GMTOFF', cc.has_member('struct tm', 'tm_gmtoff', prefix: '#include <time.h>'))
config.set('STRERROR_R_CHAR_P', cc.compiles('''
	#include <string.h>
	char test (char *buffer) { return *strerror_r (0, buffer, 1); }
''', name: 'strerror_r returns a string', args: '-D_GNU_SOURCE'))

config.set('HAVE_GSSAPI', gssapi_dep.found() ? 1 : false)
foreach header : ['gssapi/gssapi.h', 'gssapi/gssapi_generic.h', 'gssapi.h']
	config.set('HAVE_' + header.underscorify().to_upper(), gssapi_dep.found() and cc.has_header(header, dependencies: gssapi_dep) ? 1 : false)
endforeach

# How the type of a file system is found. The order matters.
fstype_headers = {
	'STATVFS': ['sys/statvfs.h', 'sys/fstyp.h'],
	'USG_STATFS': ['sys/statfs.h', 'sys/fstyp.h'],
	'AIX_STATFS': ['sys/statfs.h', 'sys/vmount.h'],
	'MNTENT': ['mntent.h'],
	'STATFS': ['sys/mount.h'],
}
foreach method : ['STATVFS', 'USG_STATFS', 'AIX_STATFS', 'MNTENT', 'STATFS']
	found = true
	foreach header : fstype_headers[method]
		found = found and cc.has_header(header)
	endforeach
	if found
		config.set('FSTYPE_' + method, true)
		break
	endif
endforeach
configure_file(output: 'config.h', configuration: config)

root_inc = include_directories('.')

path_args = [
	'-DDATADIR="@0@"'.format(datadir),
	'-DGNOMEVFS_LOCALEDIR="@0@"'.format(localedir),
	'-DLIBDIR="@0@"'.format(libdir),
	'-DPREFIX="@0@"'.format(prefix),
	'-DSYSCONFDIR="@0@"'.format(sysconfdir),
]
paths = {
	'prefix': prefix,
	'exec_prefix': prefix,
	'libdir': libdir,
	'includedir': includedir,
	'LIBEXECDIR': libexecdir,
	'MONIKER_LIBDIR': monikerdir,
	'VERSION': meson.project_version(),
}
# Adds the translations to a file that other programs read.
merge_command = [intltool_merge, '--utf8', '--quiet', '--cache=@PRIVATE_DIR@/cache', meson.current_source_dir() / 'po', '@INPUT@', '@OUTPUT@']

subdir('libgnomevfs')
subdir('imported/neon')
subdir('modules')
subdir('daemon')
subdir('monikers')
subdir('programs')
subdir('schemas')
subdir('test')
subdir('po')
subdir('doc')

foreach name : ['gnome-vfs-2.0', 'gnome-vfs-module-2.0']
	configure_file(
		input: name + '.pc.in',
		output: name + '.pc',
		configuration: paths,
		install_dir: libdir / 'pkgconfig',
	)
endforeach
