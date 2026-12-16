gsr_cflags = [
	'-DGNOMELOCALEDIR="@0@"'.format(localedir),
	'-DDATADIR="@0@"'.format(datadir),
	'-DGSR_DATADIR="@0@"'.format(datadir / 'gnome-sound-recorder'),
	'-DGNOME_ICONDIR="@0@"'.format(datadir / 'pixmaps'),
]

executable('gnome-sound-recorder',
	[
		'src/gnome-recorder.c',
		'src/gsr-window.c',
	],
	include_directories: [top_inc],
	c_args: gsr_cflags,
	dependencies: [
		libgnome_media_profiles_dep,
		gtk_dep,
		gconf_dep,
		libgnome_dep,
		libgnomeui_dep,
		gnome_vfs_dep,
		gst_dep,
		gst_pbutils_dep,
		m_dep,
	],
	install: true,
	install_rpath: install_rpath,
)

install_data('gnome-grecord.png', install_dir: datadir / 'pixmaps')
install_data('media-record.png', 'media-play.png', 'media-stop.png',
	install_dir: datadir / 'pixmaps/gnome-media/gnome-sound-recorder')
install_data('gsr.xml', install_dir: datadir / 'gnome-sound-recorder/ui')

i18n.merge_file(
	input: 'gnome-sound-recorder.desktop.in',
	output: 'gnome-sound-recorder.desktop',
	type: 'desktop',
	po_dir: '../po',
	install: true,
	install_dir: datadir / 'applications',
)

gsr_schema_conf = configuration_data()
gsr_schema_conf.set('path_to_sox', '/usr/bin/sox')
configure_file(
	input: 'gnome-sound-recorder.schemas.in.in',
	output: 'gnome-sound-recorder.schemas',
	configuration: gsr_schema_conf,
	install: true,
	install_dir: sysconfdir / 'gconf/schemas',
)

meson.add_install_script(
	install_schemas,
	gconftool.full_path(),
	sysconfdir,
	sysconfdir / 'gconf/schemas/gnome-sound-recorder.schemas',
	skip_if_destdir: true,
)

foreach language : ['C', 'de', 'es', 'fr', 'it', 'ja', 'ko', 'sv', 'zh_CN', 'zh_TW']
	xml_name = language == 'C' ? 'gnome-sound-recorder.xml' : 'grecord.xml'
	manual_dir = datadir / 'gnome/help/grecord' / language
	install_data('doc' / language / xml_name, 'doc' / language / 'legal.xml', install_dir: manual_dir)
	install_subdir('doc' / language / 'figures', install_dir: manual_dir)
	custom_target(
		input: 'doc' / language / 'grecord-@0@.omf'.format(language),
		output: '@PLAINNAME@',
		command: [preinstall, manual_dir / xml_name, '@INPUT@', '@OUTPUT@'],
		install: true,
		install_dir: datadir / 'omf/grecord',
	)
endforeach
