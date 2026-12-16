gfloppy_cflags = [
	'-DGNOMELOCALEDIR="@0@"'.format(localedir),
	'-DGLADEDIR="@0@"'.format(datadir / 'gnome-utils/glade'),
	'-DDATADIR="@0@"'.format(datadir),
]

executable('gfloppy',
	[
		'src/main.c',
		'src/gfloppy-config.c',
		'src/gfloppy.c',
		'src/progress.c',
		'src/fdformat.c',
		'src/badblocks.c',
	],
	include_directories: [top_inc, include_directories('src')],
	c_args: gfloppy_cflags,
	dependencies: gnome_utils_deps + [libglade_dep, ext2fs_dep],
	export_dynamic: true,
	install: true,
	install_rpath: install_rpath,
)

install_data('src/gfloppy2.glade', install_dir: datadir / 'gnome-utils/glade')
install_man('src/gfloppy.1')

i18n.merge_file(
	input: 'gfloppy.desktop.in',
	output: 'gfloppy.desktop',
	type: 'desktop',
	po_dir: '../po',
	install: true,
	install_dir: datadir / 'applications',
)

custom_target(
	input: 'gfloppy.schemas.in',
	output: 'gfloppy.schemas',
	command: [merge_xml, msgfmt, meson.project_source_root() / 'po', '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: sysconfdir / 'gconf/schemas',
)

meson.add_install_script(
	install_schemas,
	gconftool.full_path(),
	sysconfdir,
	sysconfdir / 'gconf/schemas/gfloppy.schemas',
	skip_if_destdir: true,
)

foreach language : ['C', 'ja', 'uk']
	manual_dir = datadir / 'gnome/help/gfloppy' / language
	install_data('doc' / language / 'gfloppy.xml', 'doc' / language / 'legal.xml', install_dir: manual_dir)
	install_subdir('doc' / language / 'figures', install_dir: manual_dir)
	custom_target(
		input: 'doc' / language / 'gfloppy-@0@.omf'.format(language),
		output: '@PLAINNAME@',
		command: [preinstall, manual_dir / 'gfloppy.xml', '@INPUT@', '@OUTPUT@'],
		install: true,
		install_dir: datadir / 'omf/gfloppy',
	)
endforeach
