install_man('totem.1', 'totem-video-thumbnailer.1')

install_data(
	'filmholes.png',
	'filmholes-big-left.png',
	'filmholes-big-right.png',
	'media-player-48.png',
	'stock_media_next.png',
	'stock_media_previous.png',
	'stock_media_pause.png',
	'stock_media_play.png',
	'playlist-16.png',
	'playlist-24.png',
	'playlist-playing.png',
	'rhythmbox-volume-max.png',
	'rhythmbox-volume-zero.png',
	'stock-tool-brightness-contrast-22.png',
	'totem.glade',
	'playlist.glade',
	'mozilla-viewer.glade',
	'popup.glade',
	'properties.glade',
	'skip_to.glade',
	'uri.glade',
	'screenshot.glade',
	'totem_logo.png',
	install_dir: datadir / 'totem',
)

install_data('media-player-48.png', install_dir: datadir / 'pixmaps')

desktop_conf = configuration_data()
desktop_conf.set('VERSION', meson.project_version())
totem_desktop_base = configure_file(
	input: 'totem.desktop.in.in.in',
	output: 'totem.desktop.in.in',
	configuration: desktop_conf,
)

totem_desktop_in = custom_target('totem-desktop-in',
	input: [totem_desktop_base, 'mime-type-list.txt', 'desktop.sh'],
	output: 'totem.desktop.in',
	command: [sh, '-c', 'cat "$1"; "$3" "$2"; echo', '--', '@INPUT0@', '@INPUT1@', '@INPUT2@'],
	capture: true,
)

i18n.merge_file(
	input: totem_desktop_in,
	output: 'totem.desktop',
	type: 'desktop',
	po_dir: '../po',
	install: true,
	install_dir: datadir / 'applications',
)

totem_mime_types_h = custom_target('totem-mime-types-h',
	input: ['mime-type-include.sh', 'mime-type-list.txt'],
	output: 'totem-mime-types.h',
	command: [sh, '@INPUT0@', '@INPUT1@'],
	capture: true,
)

configure_file(
	input: 'totem.schemas.in',
	output: 'totem.schemas',
	copy: true,
	install: true,
	install_dir: sysconfdir / 'gconf/schemas',
)

custom_target('totem-video-thumbnail-schemas',
	input: ['schemas.sh', 'mime-type-list.txt'],
	output: 'totem-video-thumbnail.schemas',
	command: [sh, '-c', '"$1" "$2" "$3" 2>/dev/null', '--', '@INPUT0@', '@INPUT1@', bindir],
	capture: true,
	install: true,
	install_dir: sysconfdir / 'gconf/schemas',
)

custom_target('totem-handlers-schemas',
	input: ['handlers.sh'],
	output: 'totem-handlers.schemas',
	command: [sh, '@INPUT0@'],
	capture: true,
	install: true,
	install_dir: sysconfdir / 'gconf/schemas',
)

foreach schema : ['totem.schemas', 'totem-video-thumbnail.schemas', 'totem-handlers.schemas']
	meson.add_install_script(
		install_schemas,
		gconftool.full_path(),
		sysconfdir,
		sysconfdir / 'gconf/schemas' / schema,
		skip_if_destdir: true,
	)
endforeach
