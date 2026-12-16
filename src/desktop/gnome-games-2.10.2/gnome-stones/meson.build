stones_cflags = [
	'-DGNOMELOCALEDIR="@0@"'.format(localedir),
	'-DDATADIR="@0@"'.format(datadir),
	'-DLIBDIR="@0@"'.format(libdir),
	'-DGNOMEPIXMAPDIR="@0@"'.format(datadir / 'pixmaps'),
	'-DCAVESDIR="@0@"'.format(datadir / 'gnome-stones'),
]

executable('gnome-stones',
	[
		'main.c',
		'game.c',
		'cave.c',
		'object.c',
		'player.c',
		'status.c',
		'io.c',
		'preferences.c',
		'view.c',
		'sound.c',
	],
	link_with: [libgames_support],
	include_directories: [top_inc, libgames_support_inc],
	c_args: stones_cflags,
	dependencies: gnome_games_deps,
	export_dynamic: true,
	install: true,
	install_rpath: install_rpath,
)

foreach mod : ['gnome-stones', 'gnomekoban']
	shared_module(mod,
		'objects/@0@.c'.format(mod),
		name_prefix: 'lib',
		include_directories: [top_inc, include_directories('.')],
		c_args: ['-DGNOMELOCALEDIR="@0@"'.format(localedir)],
		dependencies: gnome_games_deps,
		install: true,
		install_dir: libdir / 'gnome-stones/objects',
		install_rpath: install_rpath,
	)
endforeach

install_data('gnome-stones.png', 'gnome-stones-file.png', install_dir: datadir / 'pixmaps')
install_data('gnome-stonesrc', 'gnome-stonesrc.ko', install_dir: datadir)
keys_conf = configuration_data()
keys_conf.set('icondir', datadir / 'pixmaps')
configure_file(
	input: 'gnome-stones.keys.in',
	output: 'gnome-stones.keys',
	configuration: keys_conf,
	install: true,
	install_dir: datadir / 'mime-info',
)
install_data('gnome-stones.mime', install_dir: datadir / 'mime-info')
install_subdir('graphics', install_dir: datadir / 'pixmaps/gnome-stones', strip_directory: true)

foreach cave : ['default', 'tutorial', 'gnomekoban', 'atari']
	custom_target('@0@.caves'.format(cave),
		input: '@0@.caves.in'.format(cave),
		output: '@0@.caves'.format(cave),
		command: [intltool_merge, '-q', '-d', '-u', meson.project_source_root() / 'po', '@INPUT@', '@OUTPUT@'],
		install: true,
		install_dir: datadir / 'gnome-stones',
	)
endforeach

i18n.merge_file(
	input: 'gnome-stones.desktop.in',
	output: 'gnome-stones.desktop',
	type: 'desktop',
	po_dir: '../po',
	install: true,
	install_dir: datadir / 'applications',
)

configure_file(
	input: 'gnome-stones.schemas.in',
	output: 'gnome-stones.schemas',
	copy: true,
	install: true,
	install_dir: sysconfdir / 'gconf/schemas',
)
meson.add_install_script(
	install_schemas,
	gconftool.full_path(),
	sysconfdir,
	sysconfdir / 'gconf/schemas/gnome-stones.schemas',
	skip_if_destdir: true,
)

manual_dir = datadir / 'gnome/help/gnome-stones/C'
install_data('help/C/gnome-stones.xml', 'help/C/legal.xml', install_dir: manual_dir)
install_subdir('help/C/figures', install_dir: manual_dir)
custom_target(
	input: 'help/C/gnome-stones-C.omf',
	output: '@PLAINNAME@',
	command: [preinstall, manual_dir / 'gnome-stones.xml', '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: datadir / 'omf/gnome-stones',
)
