project('ORBit2', 'c',
	version: '2.12.5',
	meson_version: '>= 1.3.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'warning_level=2', 'werror=true'],
)

# Raise this when the IDL compiler gains a feature that needs help from the libraries.
orbit_serial = 20

cc = meson.get_compiler('c')
add_project_arguments(
	cc.get_supported_arguments('-Wmissing-declarations', '-Wmissing-prototypes', '-Wno-unused-parameter'),
	# The marshalling code reads and writes values through pointers to other types.
	'-fno-strict-aliasing',
	'-DORBIT2_INTERNAL_API',
	get_option('trace') ? ['-DG_ENABLE_DEBUG'] : [],
	language: 'c',
)

glib_dep = [
	dependency('glib-2.0', version: '>= 2.68'),
	dependency('gobject-2.0'),
	dependency('gthread-2.0'),
	dependency('gmodule-2.0'),
]
libidl_dep = dependency('libIDL-2.0', version: '>= 0.8.2')
popt_dep = dependency('popt')
m_dep = cc.find_library('m', required: false)
socket_deps = [
	cc.find_library('socket', required: false),
	cc.find_library('nsl', required: false),
	cc.find_library('resolv', required: false),
]

prefix = get_option('prefix')
bindir = prefix / get_option('bindir')
datadir = prefix / get_option('datadir')
includedir = prefix / get_option('includedir')
libdir = prefix / get_option('libdir')
# Installed files in a private prefix name the folder of their libraries, which the dynamic linker doesn't search.
install_rpath = prefix in ['/usr', '/usr/local'] ? '' : libdir
sysconfdir = prefix / get_option('sysconfdir')
typelib_dir = libdir / 'orbit-2.0'

config = configuration_data()
config.set('ENABLE_HTTP', get_option('http'))
config.set('ORBIT_PURIFY', get_option('purify'))
foreach header : [
	'arpa/inet.h', 'arpa/nameser.h', 'netdb.h', 'netinet/in.h', 'netinet/tcp.h', 'resolv.h', 'sys/select.h',
	'sys/socket.h', 'sys/sockio.h', 'sys/time.h', 'sys/uio.h', 'sys/un.h', 'sys/wait.h', 'syslog.h', 'unistd.h',
	'utime.h',
]
	config.set('HAVE_' + header.underscorify().to_upper(), cc.has_header(header))
endforeach
foreach function : ['getaddrinfo', 'getnameinfo', 'inet_pton', 'sigaction', 'syslog']
	config.set('HAVE_' + function.to_upper(), cc.has_function(function, dependencies: socket_deps))
endforeach
config.set('HAVE_SOCKADDR_SA_LEN', cc.has_member('struct sockaddr', 'sa_len', prefix: '#include <sys/socket.h>'))
configure_file(output: 'config.h', configuration: config)

versions = meson.project_version().split('.')
paths = configuration_data({
	'prefix': prefix,
	'exec_prefix': prefix,
	'bindir': bindir,
	'includedir': includedir,
	'libdir': libdir,
	'ORBIT_VERSION': meson.project_version(),
	'PACKAGE': meson.project_name(),
	'LIBS': '',
})
foreach name : ['ORBit-2.0.pc', 'ORBit-CosNaming-2.0.pc', 'ORBit-imodule-2.0.pc']
	configure_file(input: name + '.in', output: name, configuration: paths, install_dir: libdir / 'pkgconfig')
endforeach
configure_file(
	input: 'orbit2-config.in',
	output: 'orbit2-config',
	configuration: paths,
	install_dir: bindir,
	install_mode: 'rwxr-xr-x',
)
install_data('ORBit2.m4', install_dir: datadir / 'aclocal')

root_inc = include_directories('.')
orbit_inc = include_directories('include', 'linc2/include')
idl_inc = [
	'-I' + meson.current_source_dir() / 'src/idl/CORBA_PIDL',
	'-I' + meson.current_source_dir() / 'src/idl/CORBA',
	'-I' + meson.current_source_dir() / 'src/idl/misc',
	'-I' + meson.current_source_dir() / 'src/idl/interop',
	'-I' + meson.current_source_dir() / 'src/orb/orb-core',
]

subdir('linc2')
subdir('include/orbit')
subdir('src/idl-compiler')

python = import('python').find_installation()
orbit_idl_command = [python, files('build-aux/run-orbit-idl.py'), orbit_idl]

# Object and TypeCode are IDL keywords, so the ORB's own interfaces are compiled under other names.
orb_idl_command = orbit_idl_command + [
	'--rename', 'OObject=Object', '--rename', 'TTypeCode=TypeCode', '@INPUT@', '@OUTPUT@', '--',
	'--define=Object=OObject', '--define=TypeCode=TTypeCode', idl_inc,
]
orb_header_command = orb_idl_command + ['--noskels', '--nodefskels', '--nostubs', '--noidata', '--nocommon']
orb_common_command = orb_idl_command + ['--noskels', '--nodefskels', '--nostubs', '--noidata', '--noheaders']
orb_idl_sources = files(
	'src/orb/dynamic/dynamic-defs.idl',
	'src/orb/orb-core/corba-defs.idl',
	'src/orb/orb-core/iop-defs.idl',
	'src/orb/orb-core/orbit-interface.idl',
	'src/orb/poa/poa-defs.idl',
)

orbit_headers = []
subdir('include/orbit/orb-core')
subdir('include/orbit/poa')
subdir('include/orbit/dynamic')
subdir('src/orb')
subdir('src/services/imodule')
subdir('src/services/name')
subdir('test')
