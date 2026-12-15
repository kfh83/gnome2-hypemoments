project('at-spi', 'c',
	version: '1.6.6',
	meson_version: '>= 1.6.0',
	default_options: ['c_std=gnu17', 'warning_level=2', 'werror=true'],
)

cc = meson.get_compiler('c')

prefix = get_option('prefix')
datadir = prefix / get_option('datadir')
libdir = prefix / get_option('libdir')
libexecdir = prefix / get_option('libexecdir')
includedir = prefix / get_option('includedir')
install_rpath = prefix in ['/usr', '/usr/local'] ? '' : libdir

add_project_arguments(
	cc.get_supported_arguments([
		'-Wmissing-declarations',
		'-Wmissing-prototypes',
		'-Wno-unused-parameter',
		'-fno-strict-aliasing',
	]),
	'-DHAVE_CONFIG_H',
	language: 'c',
)

conf = configuration_data()
conf.set_quoted('PACKAGE', meson.project_name())
conf.set_quoted('VERSION', meson.project_version())

x11_dep = dependency('x11')
xext_dep = dependency('xext')
xtst_dep = dependency('xtst')
xi_dep = dependency('xi')
popt_dep = dependency('popt')

if cc.has_function('XkbQueryExtension', dependencies: x11_dep) and cc.has_header('X11/XKBlib.h')
	conf.set('HAVE_XKB', 1)
endif

configure_file(output: 'config.h', configuration: conf)

libbonobo_dep = dependency('libbonobo-2.0', version: '>= 1.107.0')
bonobo_act_dep = dependency('bonobo-activation-2.0')
orbit_dep = dependency('ORBit-2.0')
atk_dep = dependency('atk', version: '>= 1.7.2')
gtk_dep = dependency('gtk+-2.0', version: '>= 2.0.0')
gail_dep = dependency('gail', version: '>= 1.3.0')

orbit_idl = find_program('orbit-idl-2')
idl_args = [
	'-I', bonobo_act_dep.get_variable('idldir'),
	'-I', libbonobo_dep.get_variable('idldir'),
	'-I', meson.project_source_root() / 'idl',
]

top_inc = include_directories('.')

pc_conf = {
	'prefix': prefix,
	'exec_prefix': prefix,
	'libdir': libdir,
	'includedir': includedir,
	'datadir': datadir,
	'VERSION': meson.project_version(),
	'X_CFLAGS': '',
}

foreach pc : ['libspi-1.0.pc', 'cspi-1.0.pc', 'libloginhelper-1.0.pc']
	configure_file(
		input: pc + '.in',
		output: pc,
		configuration: pc_conf,
		install_dir: libdir / 'pkgconfig',
	)
endforeach

subdir('idl')
subdir('libspi')
subdir('login-helper')
subdir('cspi')
subdir('registryd')
subdir('atk-bridge')
subdir('docs')
subdir('test')
