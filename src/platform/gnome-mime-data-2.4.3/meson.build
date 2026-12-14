project('gnome-mime-data',
	version: '2.4.3',
	meson_version: '>= 1.3.0',
)

i18n = import('i18n')

prefix = get_option('prefix')
datadir = prefix / get_option('datadir')
libdir = prefix / get_option('libdir')
sysconfdir = prefix / get_option('sysconfdir')

custom_target(
	input: 'gnome-vfs.keys.in',
	output: 'gnome-vfs.keys',
	command: [
		find_program('intltool-merge'), '--keys-style', '--utf8', '--quiet', '--cache=@PRIVATE_DIR@/cache',
		meson.current_source_dir() / 'po', '@INPUT@', '@OUTPUT@',
	],
	depend_files: 'po/LINGUAS',
	env: {'LC_ALL': 'C.UTF-8'},
	install: true,
	install_dir: datadir / 'mime-info',
)
install_data('gnome-vfs.mime', install_dir: datadir / 'mime-info')
install_data('gnome-vfs.applications', install_dir: datadir / 'application-registry')
install_data('gnome-vfs-mime-magic', install_dir: sysconfdir)

configure_file(
	input: 'gnome-mime-data-2.0.pc.in',
	output: 'gnome-mime-data-2.0.pc',
	configuration: {
		'prefix': prefix,
		'exec_prefix': prefix,
		'libdir': libdir,
		'includedir': prefix / get_option('includedir'),
		'VERSION': meson.project_version(),
	},
	install: true,
	install_dir: libdir / 'pkgconfig',
)
# Configure checks of other components ask for it by name.
meson.override_dependency('gnome-mime-data-2.0', declare_dependency(version: meson.project_version()))

subdir('po')

test('mime-files', find_program('perl'), args: files('check-mime.pl'), workdir: meson.current_source_dir())
