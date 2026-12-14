version_info = files('version-info.c')
about_inc = include_directories('.')

executable('gnome-about', 'gnome-about.c', version_info,
	c_args: '-DGNOME_ICONDIR="@0@"'.format(datadir / 'pixmaps'),
	include_directories: root_inc,
	dependencies: [common_deps, xml_dep, dependency('libgnomecanvas-2.0', include_type: 'system')],
	install: true,
	install_rpath: install_rpath,
)

i18n.merge_file(
	input: configure_file(
		input: 'gnome-about.desktop.in',
		output: 'gnome-about.desktop.in',
		configuration: {'VERSION': meson.project_version()},
	),
	output: 'gnome-about.desktop',
	type: 'desktop',
	po_dir: '../po',
	install: true,
	install_dir: datadir / 'applications',
)

# SOURCE_DATE_EPOCH gives every build of a package the same date: https://reproducible-builds.org/specs/source-date-epoch/
build_date = run_command(python, '-c',
	'import os, time; print(time.strftime("%Y-%m-%d", time.gmtime(int(os.environ.get("SOURCE_DATE_EPOCH", time.time())))))',
	check: true,
).stdout().strip()
gnome_version = meson.project_version().split('.')
about_dir = datadir / 'gnome-about'
po_files = []
foreach language : import('fs').read('../po/LINGUAS').strip().split('\n')
	po_files += '../po' / language + '.po'
endforeach
custom_target(
	input: configure_file(
		input: '../gnome-version.xml.in',
		output: 'gnome-version.xml.in',
		configuration: {
			'PLATFORM': gnome_version[0],
			'MINOR': gnome_version[1],
			'MICRO': gnome_version[2],
			'DISTRIBUTOR': get_option('distributor'),
			'DATE': build_date,
		},
	),
	output: 'gnome-version.xml',
	command: [
		find_program('merge-xml', 'merge_xml.py', dirs: meson.project_source_root() / '../../../tools'),
		find_program('msgfmt'), meson.current_source_dir() / '../po', '@INPUT@', '@OUTPUT@',
	],
	depend_files: po_files,
	install: true,
	install_dir: about_dir,
)
install_data('gnome-64.gif', install_dir: about_dir)
install_subdir('headers', install_dir: about_dir)
