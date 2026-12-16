gnome_cd_cflags = [
	'-DGNOMELOCALEDIR="@0@"'.format(localedir),
	'-DDATADIR="@0@"'.format(datadir),
	'-DGNOME_ICONDIR="@0@"'.format(datadir / 'pixmaps'),
	'-DTHEME_DIR="@0@"'.format(datadir / 'pixmaps/gnome-cd/themes'),
]

gnome_cd_deps = [
	gtk_dep,
	gail_dep,
	gconf_dep,
	libgnome_dep,
	libgnomeui_dep,
	libnautilus_burn_dep,
	x11_dep,
	m_dep,
]

libgnomecdaccess = static_library('gnomecdaccess',
	[
		'access/cddisplayaccessible.c',
		'access/cddisplayaccessiblefactory.c',
		'access/pangoaccessible.c',
		'access/pangoaccessiblefactory.c',
		'access/factory.c',
		cddb_corba[0],
	],
	include_directories: [top_inc, cddb_inc, include_directories('.')],
	c_args: gnome_cd_cflags,
	dependencies: gnome_cd_deps,
)

executable('gnome-cd',
	[
		'eggtrayicon.c',
		'gnome-cd.c',
		'callbacks.c',
		'cddb.c',
		'cdrom.c',
		'display.c',
		'linux-cdrom.c',
		'preferences.c',
		'cd-selection.c',
		'theme.c',
		cddb_corba[0],
	],
	link_with: [libgnomecdaccess, libcddb_slave2],
	include_directories: [top_inc, cddb_inc, include_directories('access')],
	c_args: gnome_cd_cflags,
	dependencies: gnome_cd_deps,
	install: true,
	install_rpath: install_rpath,
)

install_data('gnome-cd.png', install_dir: datadir / 'pixmaps')
install_data(
	'images/media-play.png',
	'images/media-pause.png',
	'images/media-stop.png',
	'images/media-prev.png',
	'images/media-next.png',
	'images/media-ffwd.png',
	'images/media-rewind.png',
	'images/media-eject.png',
	'images/media-record.png',
	'images/once.png',
	'images/cd.png',
	'images/repeat.png',
	'images/track.png',
	'images/disc.png',
	install_dir: datadir / 'pixmaps/gnome-cd',
)

foreach theme : ['lcd', 'red-lcd', 'media', 'None']
	install_subdir('images/@0@-theme'.format(theme),
		install_dir: datadir / 'pixmaps/gnome-cd/themes',
		strip_directory: false,
	)
endforeach

i18n.merge_file(
	input: 'gnome-cd.desktop.in',
	output: 'gnome-cd.desktop',
	type: 'desktop',
	po_dir: '../po',
	install: true,
	install_dir: datadir / 'applications',
)

cd_schema_conf = configuration_data()
cd_schema_conf.set('default_cd_device', '/dev/cdrom')
configure_file(
	input: 'gnome-cd.schemas.in.in',
	output: 'gnome-cd.schemas',
	configuration: cd_schema_conf,
	install: true,
	install_dir: sysconfdir / 'gconf/schemas',
)

meson.add_install_script(
	install_schemas,
	gconftool.full_path(),
	sysconfdir,
	sysconfdir / 'gconf/schemas/gnome-cd.schemas',
	skip_if_destdir: true,
)

foreach language : ['C', 'de', 'es', 'fr', 'it', 'ja', 'ko', 'sv', 'zh_CN', 'zh_TW']
	manual_dir = datadir / 'gnome/help/gnome-cd' / language
	install_data('doc' / language / 'gnome-cd.xml', 'doc' / language / 'legal.xml', install_dir: manual_dir)
	install_subdir('doc' / language / 'figures', install_dir: manual_dir)
	custom_target(
		input: 'doc' / language / 'gnome-cd-@0@.omf'.format(language),
		output: '@PLAINNAME@',
		command: [preinstall, manual_dir / 'gnome-cd.xml', '@INPUT@', '@OUTPUT@'],
		install: true,
		install_dir: datadir / 'omf/gnome-cd',
	)
endforeach
