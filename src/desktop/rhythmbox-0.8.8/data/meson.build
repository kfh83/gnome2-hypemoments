pc_conf = configuration_data()
pc_conf.set('prefix', prefix)
pc_conf.set('exec_prefix', '${prefix}')
pc_conf.set('libdir', libdir)
pc_conf.set('includedir', includedir)
pc_conf.set('datadir', datadir)
pc_conf.set('VERSION', meson.project_version())

configure_file(
	input: 'rhythmbox.pc.in',
	output: 'rhythmbox.pc',
	configuration: pc_conf,
	install: true,
	install_dir: libdir / 'pkgconfig',
)

custom_target('GNOME_Rhythmbox.server',
	input: 'GNOME_Rhythmbox.server.in',
	output: 'GNOME_Rhythmbox.server',
	command: [intltool_merge, '-o', '-u', '-q', po_dir, '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: libdir / 'bonobo/servers',
)

i18n.merge_file(
	input: 'rhythmbox.desktop.in',
	output: 'rhythmbox.desktop',
	type: 'desktop',
	po_dir: po_dir,
	install: true,
	install_dir: datadir / 'applications',
)

install_data('rhythmbox.png', install_dir: datadir / 'pixmaps')
install_data('rhythmbox.applications', install_dir: datadir / 'application-registry')
install_data('iradio-initial.pls', install_dir: pkgdatadir)
install_data('ui/rhythmbox-ui.xml', install_dir: datadir / 'gnome-2.0/ui')

custom_target('rhythmbox.keys',
	input: ['generate-keys.sh', 'rhythmbox.applications'],
	output: 'rhythmbox.keys',
	command: [find_program('sh'), '@INPUT0@', '@INPUT1@'],
	capture: true,
	install: true,
	install_dir: datadir / 'mime-info',
)

schemadir = sysconfdir / 'gconf/schemas'
install_data('rhythmbox.schemas', install_dir: schemadir)
meson.add_install_script(
	install_schemas,
	gconftool.full_path(),
	sysconfdir,
	schemadir / 'rhythmbox.schemas',
	skip_if_destdir: true,
)

install_data(
	[
		'art/rhythmbox-next.png',
		'art/rhythmbox-play.png',
		'art/rhythmbox-pause.png',
		'art/rhythmbox-stop.png',
		'art/rhythmbox-previous.png',
		'art/rhythmbox-rewind.png',
		'art/rhythmbox-shuffle.png',
		'art/rhythmbox-visuals.png',
		'art/rhythmbox-repeat.png',
		'art/rhythmbox-playlist.png',
		'art/rhythmbox-playlist-menu.png',
		'art/rhythmbox-library.png',
		'art/rhythmbox-iradio.png',
		'art/rhythmbox-playing.png',
		'art/rhythmbox-paused.png',
		'art/rhythmbox-album.png',
		'art/rhythmbox-volume-min.png',
		'art/rhythmbox-volume-max.png',
		'art/rhythmbox-volume-medium.png',
		'art/rhythmbox-volume-mute.png',
		'art/rhythmbox-volume-zero.png',
		'art/rhythmbox-tray-icon.png',
		'art/rhythmbox-set-star.png',
		'art/rhythmbox-automatic-playlist.png',
		'art/rhythmbox-unset-star.png',
		'art/rhythmbox-no-star.png',
		'art/rhythmbox-audiocd.png',
		'art/rhythmbox-dnd.png',
		'art/rhythmbox-ipod.png',
		'art/about-logo.png',
	],
	install_dir: pkgdatadir / 'art',
)

install_data(
	[
		'glade/general-prefs.glade',
		'glade/library-prefs.glade',
		'glade/song-info.glade',
		'glade/song-info-multiple.glade',
		'glade/load-failure.glade',
		'glade/station-new.glade',
		'glade/station-properties.glade',
		'glade/create-playlist.glade',
		'glade/druid.glade',
		'glade/uri.glade',
	],
	install_dir: pkgdatadir / 'glade',
)
