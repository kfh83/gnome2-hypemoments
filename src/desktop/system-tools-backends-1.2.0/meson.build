project('system-tools-backends',
	version: '1.2.0',
	meson_version: '>= 1.3.0',
)

i18n = import('i18n')
pkgconfig = import('pkgconfig')

gettext_package = 'setup-tools-backends'

prefix = get_option('prefix')
datadir = prefix / get_option('datadir')
localedir = prefix / get_option('localedir')
scriptsdir = datadir / 'setup-tool-backends/scripts'
filesdir = datadir / 'setup-tool-backends/files'

perl = find_program('perl')

conf = configuration_data()
conf.set('VERSION', meson.project_version())
conf.set('GETTEXT_PACKAGE', gettext_package)
conf.set('scriptsdir', scriptsdir)
conf.set('filesdir', filesdir)
conf.set('localedir', localedir)

backends = [
	'dhcpd-conf',
	'disks-conf',
	'memory-conf',
	'network-conf',
	'services-conf',
	'shares-conf',
	'time-conf',
	'users-conf',
	'boot-conf',
	'print-conf',
	'mouse-conf',
	'internetsharing-conf',
	'package-conf',
	'display-conf',
	'font-conf',
]

perl_libs = [
	'boot.pl',
	'boot-grub.pl',
	'boot-lilo.pl',
	'boot-yaboot.pl',
	'dhcpd.pl',
	'debug.pl',
	'file.pl',
	'filesys.pl',
	'font.pl',
	'general.pl',
	'ishare.pl',
	'media.pl',
	'network.pl',
	'parse.pl',
	'partition.pl',
	'platform.pl',
	'print.pl',
	'process.pl',
	'replace.pl',
	'report.pl',
	'service.pl',
	'service-list.pl',
	'share.pl',
	'tokenizer.pl',
	'util.pl',
	'x.pl',
	'xml.pl',
]

configured_scripts = []
foreach f : backends + perl_libs
	configured_scripts += configure_file(
		input: f + '.in',
		output: f,
		configuration: conf,
		install: true,
		install_dir: scriptsdir,
		install_mode: 'rwxr-xr-x',
	)
endforeach

install_data('guess_system.sh', 'type1inst',
	install_dir: scriptsdir,
	install_mode: 'rwxr-xr-x',
)

install_data('files/general_isdn_ppp_options', install_dir: filesdir)
install_data('m4macros/system-tools-backends.m4', install_dir: datadir / 'aclocal')

pkgconfig.generate(
	filebase: 'system-tools-backends',
	name: 'gst-backends',
	description: 'GNOME System Tools backends',
	version: meson.project_version(),
	variables: [
		'filessdir=' + filesdir,
		'filesdir=' + filesdir,
		'backenddir=' + scriptsdir,
	],
)

stb_dep = declare_dependency(
	variables: {
		'filessdir': filesdir,
		'filesdir': filesdir,
		'backenddir': scriptsdir,
	},
)
meson.override_dependency('system-tools-backends', stb_dep)

subdir('po')

foreach f : backends
	test('perl-syntax-' + f,
		perl,
		args: ['-c', meson.current_source_dir() / (f + '.in')],
		workdir: meson.current_source_dir(),
		suite: 'system-tools-backends',
	)
endforeach
