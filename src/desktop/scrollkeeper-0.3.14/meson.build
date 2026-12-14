project('scrollkeeper', 'c',
	version: '0.3.14',
	meson_version: '>= 1.6.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'warning_level=2', 'werror=true'],
)

i18n = import('i18n')
python = import('python').find_installation()

add_project_arguments(
	meson.get_compiler('c').get_supported_arguments('-Wmissing-declarations', '-Wmissing-prototypes', '-Wno-unused-parameter'),
	language: 'c',
)

library_deps = [
	dependency('glib-2.0', version: '>= 2.68'),
	dependency('libxml-2.0', version: '>= 2.4.19', include_type: 'system'),
	dependency('libxslt', include_type: 'system'),
]

prefix = get_option('prefix')
bindir = prefix / get_option('bindir')
datadir = prefix / get_option('datadir')
sysconfdir = prefix / get_option('sysconfdir')
localstatedir = prefix / get_option('localstatedir')
pkgdatadir = datadir / 'scrollkeeper'
pkglocalstatedir = localstatedir / 'lib/scrollkeeper'
dtd_dir = datadir / 'xml/scrollkeeper/dtds'
omf_dir = datadir / 'omf'
config_file = sysconfdir / 'scrollkeeper.conf'
log_file = localstatedir / 'log/scrollkeeper.log'

omf_dirs = get_option('omfdirs')
if omf_dirs == ''
	omf_dirs = ':'.join([omf_dir, '/usr/local/share/omf', '/usr/share/omf'])
endif

config = configuration_data()
config.set_quoted('PACKAGE', 'scrollkeeper')
configure_file(output: 'config.h', configuration: config)
include_dirs = include_directories('.', 'libs')

installed_paths = []
foreach name, path : {
	'LOCALE': prefix / get_option('localedir'),
	'DATABASE': pkglocalstatedir,
	'TEMPLATE': pkgdatadir / 'Templates',
	'STYLESHEET': pkgdatadir / 'stylesheets',
	'DTD': dtd_dir,
	'OMF': omf_dir,
}
	installed_paths += '-DSK_@0@_DIR="@1@"'.format(name, path)
endforeach
installed_paths += ['-DSK_CONFIG_FILE="@0@"'.format(config_file), '-DSK_LOG_FILE="@0@"'.format(log_file)]

script_paths = {
	'version': meson.project_version(),
	'prefix': prefix,
	'bindir': bindir,
	'localstatedir': localstatedir,
	'pkglocalstatedir': pkglocalstatedir,
	'pkgdatadir': pkgdatadir,
	'omfdir': omf_dir,
	'log_file': log_file,
}

subdir('libs')
programs = {
	'scrollkeeper-extract': files('extract/src/scrollkeeper-extract.c'),
	'scrollkeeper-get-cl': files('cl/src/get-cl.c'),
	'scrollkeeper-install': files('cl/src/scrollkeeper-install.c'),
	'scrollkeeper-preinstall': files('cl/src/preinstall.c'),
	'scrollkeeper-uninstall': files('cl/src/scrollkeeper-uninstall.c'),
	'scrollkeeper-update': files('cl/src/update.c'),
}
foreach name, source : programs
	program = executable(name, source, paths_source,
		c_args: installed_paths,
		link_with: library,
		dependencies: library_deps,
		include_directories: include_dirs,
		install: true,
	)
	if name == 'scrollkeeper-preinstall'
		preinstall = program
	endif
endforeach
meson.override_find_program('scrollkeeper-preinstall', preinstall)

subdir('cl/templates')
subdir('extract')
subdir('scripts')
subdir('man')
subdir('doc')
subdir('po')
subdir('tests')

configure_file(
	input: 'config/scrollkeeper.conf.in',
	output: 'scrollkeeper.conf',
	configuration: {'OMFDIRS': omf_dirs},
	install_dir: sysconfdir,
)
install_emptydir(localstatedir / 'lib')
install_emptydir(localstatedir / 'log')
install_data('AUTHORS', 'ChangeLog', 'COPYING', 'COPYING.DOC', 'NEWS', 'README', 'TODO', 'scrollkeeper-spec.txt',
	install_dir: datadir / 'doc/scrollkeeper-0.3.14',
)

# Registers every manual that the same installation put in place
meson.add_install_script('sh', bindir / 'scrollkeeper-rebuilddb', '-q', skip_if_destdir: true)
