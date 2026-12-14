project('gnome-backgrounds',
	version: '2.10.2',
	meson_version: '>= 1.6.0',
)

datadir = get_option('prefix') / get_option('datadir')
merge_xml = find_program('merge-xml', 'merge_xml.py', dirs: meson.project_source_root() / '../../../tools')
po_files = []
foreach language : import('fs').read('po/LINGUAS').strip().split('\n')
	po_files += 'po' / language + '.po'
endforeach

background_sets = {
	'branded': [
		'GNOME-Aqua.jpg',
		'GNOME-FraserIsland.jpg',
		'GNOME-Redblurred.jpg',
		'GNOME-Weirdcolours.jpg',
	],
	'tiles': [
		'alien-artifact-trans.png',
		'cow-trans.png',
		'tiles-trans.png',
	],
	'translucent': [
		'ellipsis.png',
		'rects.png',
		'tentacles.png',
	],
}

lists = []
foreach name, pictures : background_sets
	foreach picture : pictures
		install_data(name / picture, install_dir: datadir / 'pixmaps/backgrounds/gnome' / name)
	endforeach

	list = 'gnome-' + name + '.xml'
	lists += custom_target(
		input: configure_file(
			input: name / list + '.in',
			output: list + '.in',
			configuration: {'datadir': datadir},
		),
		output: list,
		command: [merge_xml, find_program('msgfmt'), meson.current_source_dir() / 'po', '@INPUT@', '@OUTPUT@'],
		depend_files: po_files,
		install: true,
		install_dir: datadir / 'gnome-background-properties',
	)
endforeach

subdir('tests')
subdir('po')
