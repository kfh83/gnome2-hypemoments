project('yelp', 'c', 'cpp',
	version: '2.10.0',
	meson_version: '>= 1.6.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'cpp_std=gnu++98', 'warning_level=2', 'werror=true'],
)

i18n = import('i18n')
gnome = import('gnome')
cc = meson.get_compiler('c')
cxx = meson.get_compiler('cpp')
tools_dir = meson.project_source_root() / '../../../tools'

gettext_package = 'yelp'

prefix = get_option('prefix')
bindir = prefix / get_option('bindir')
datadir = prefix / get_option('datadir')
libdir = prefix / get_option('libdir')
libexecdir = prefix / get_option('libexecdir')
localedir = prefix / get_option('localedir')
sysconfdir = prefix / get_option('sysconfdir')
pkgdatadir = datadir / 'yelp'
schemadir = sysconfdir / 'gconf/schemas'
serverdir = libdir / 'bonobo/servers'
mozilla_xpcom_dep = dependency('mozilla-xpcom')
mozilla_gtkmozembed_dep = dependency('mozilla-gtkmozembed')
mozilla_include_root = mozilla_gtkmozembed_dep.get_variable('build_includedir', default_value: mozilla_gtkmozembed_dep.get_variable('includedir'))
mozilla_home = mozilla_gtkmozembed_dep.get_variable('libdir')
mozilla_build_home = mozilla_gtkmozembed_dep.get_variable('build_libdir', default_value: mozilla_home)

# Installed files name Mozilla's private library folder, and the prefix libdir when outside /usr or /usr/local.
install_rpath = prefix in ['/usr', '/usr/local'] ? mozilla_home : mozilla_home + ':' + libdir

add_project_arguments(
	cc.get_supported_arguments('-Wmissing-declarations', '-Wmissing-prototypes', '-Wno-unused-parameter'),
	'-fno-strict-aliasing',
	'-DHAVE_CONFIG_H',
	language: 'c',
)
add_project_arguments(
	cxx.get_supported_arguments(
		'-Wno-unused-parameter',
		'-fno-builtin-wcslen',
		'-fno-builtin-wmemchr',
		'-fno-builtin-wmemcmp',
		'-fno-builtin-wmemset',
		'-fno-builtin-wcscmp',
		'-fno-builtin-wcschr',
	),
	'-fno-rtti',
	'-fno-strict-aliasing',
	'-fshort-wchar',
	'-DHAVE_CONFIG_H',
	language: 'cpp',
)

gdu_dep = dependency('gnome-doc-utils', version: '>= 0.1.1')
vfs_dep = dependency('gnome-vfs-2.0', version: '>= 1.1')
bonobo_dep = dependency('libbonobo-2.0', version: '>= 1.108.0')
bonobo_act_dep = dependency('bonobo-activation-2.0')
gtk_dep = dependency('gtk+-2.0', version: '>= 2.24', include_type: 'system')
popt_dep = dependency('popt')
zlib_dep = dependency('zlib')
bzip2_dep = dependency('bzip2', required: false)
if not bzip2_dep.found()
	bzip2_dep = cc.find_library('bz2', required: false)
endif

yelp_deps = [
	dependency('gconf-2.0'),
	vfs_dep,
	gtk_dep,
	bonobo_dep,
	bonobo_act_dep,
	dependency('ORBit-2.0'),
	dependency('libglade-2.0', version: '>= 2.0.0'),
	dependency('libgnome-2.0', version: '>= 2.0.2'),
	dependency('libgnomeui-2.0', version: '>= 1.103.0'),
	mozilla_gtkmozembed_dep,
	mozilla_xpcom_dep,
	dependency('libxml-2.0', version: '>= 2.6.5', include_type: 'system'),
	dependency('libxslt', version: '>= 1.1.4', include_type: 'system'),
	dependency('libexslt', version: '>= 0.8.1', include_type: 'system'),
	popt_dep,
	zlib_dep,
	bzip2_dep,
]

orbit_idl = find_program('orbit-idl-2')
idl_args = [
	'-I', bonobo_dep.get_variable('idldir'),
	'-I', bonobo_act_dep.get_variable('idldir'),
]
intltool_merge = find_program('intltool-merge')
msgfmt = find_program('msgfmt')
merge_xml = find_program('merge-xml', 'merge_xml.py', dirs: tools_dir)

merge_command = [intltool_merge, '--utf8', '--quiet', '--cache=@PRIVATE_DIR@/cache', meson.current_source_dir() / 'po', '@INPUT@', '@OUTPUT@']
merge_env = {'LC_ALL': 'C.UTF-8'}

enable_man = get_option('man')
enable_info = get_option('info')

config = configuration_data()
config.set('ENABLE_NLS', 1)
config.set_quoted('GETTEXT_PACKAGE', gettext_package)
config.set_quoted('GNOMELOCALEDIR', localedir)
config.set_quoted('PACKAGE', meson.project_name())
config.set_quoted('VERSION', meson.project_version())
if enable_man
	config.set('ENABLE_MAN', 1)
endif
if enable_info
	config.set('ENABLE_INFO', 1)
endif
if bzip2_dep.found()
	config.set('HAVE_LIBBZ2', 1)
endif
if host_machine.system() == 'linux'
	config.set('HAVE_MAN_WHEREIS', 1)
endif
configure_file(output: 'config.h', configuration: config)
root_inc = include_directories('.')

with_display = find_program('with-display', 'with_display.py', dirs: tools_dir)
python = find_program('python3')
run_gconf = find_program('run-with-gconfd', required: false)
run_bonobo = find_program('bonobo-run-test', required: false)
if run_gconf.found()
	gconfd = find_program('gconfd-2')
	gconftool = find_program('gconftool-2')
endif
if run_bonobo.found()
	activation_server = find_program('bonobo-activation-server')
endif

test_env = {
	'LC_ALL': 'C.UTF-8',
	'MOZILLA_FIVE_HOME': mozilla_build_home,
	'GNOME_VFS_MODULE_PATH': vfs_dep.get_variable('modules', default_value: ''),
	'GNOME_VFS_MODULE_CONFIG_PATH': vfs_dep.get_variable('module_config', default_value: ''),
}

subdir('idl')
subdir('src')
subdir('stylesheets')
subdir('data')
subdir('po')
subdir('tests')

desktop_in = configure_file(
	input: 'yelp.desktop.in.in',
	output: 'yelp.desktop.in',
	configuration: {'VERSION': meson.project_version()},
)
custom_target(
	input: desktop_in,
	output: 'yelp.desktop',
	command: [merge_command, '--desktop-style'],
	env: merge_env,
	install: true,
	install_dir: datadir / 'applications',
)

install_data('important_docs.xml', install_dir: pkgdatadir)

meson.add_install_script(
	find_program('install-schemas', 'install_schemas.py', dirs: tools_dir),
	find_program('gconftool-2').full_path(), sysconfdir, schemas,
	skip_if_destdir: true,
)
