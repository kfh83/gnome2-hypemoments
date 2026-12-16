logview_cflags = [
	'-DG_LOG_DOMAIN="gnome-system-log"',
	'-DGNOMELOCALEDIR="@0@"'.format(localedir),
	'-DDATADIR="@0@"'.format(datadir),
	'-DLOGVIEWINSTALLPREFIX="@0@/"'.format(prefix),
]

executable('gnome-system-log',
	[
		'about.c',
		'actions.c',
		'calendar.c',
		'config.c',
		'desc_db.c',
		'info.c',
		'log_repaint.c',
		'logrtns.c',
		'logview.c',
		'misc.c',
		'monitor.c',
		'userprefs.c',
		'zoom.c',
		'logview-findbar.c',
	],
	include_directories: [top_inc],
	c_args: logview_cflags,
	dependencies: gnome_utils_deps,
	install: true,
	install_rpath: install_rpath,
)

install_man('gnome-system-log.1')
install_data(
	'gnome-system-log-descript.db',
	'gnome-system-log-regexp.db',
	'gnome-system-log-actions.db',
	install_dir: datadir / 'gnome-system-log',
)

i18n.merge_file(
	input: 'gnome-system-log.desktop.in',
	output: 'gnome-system-log.desktop',
	type: 'desktop',
	po_dir: '../po',
	install: true,
	install_dir: datadir / 'applications',
)

custom_target(
	input: 'logview.schemas.in',
	output: 'logview.schemas',
	command: [merge_xml, msgfmt, meson.project_source_root() / 'po', '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: sysconfdir / 'gconf/schemas',
)

meson.add_install_script(
	install_schemas,
	gconftool.full_path(),
	sysconfdir,
	sysconfdir / 'gconf/schemas/logview.schemas',
	skip_if_destdir: true,
)

foreach language : ['C', 'de', 'es', 'fr', 'it', 'ja', 'ko', 'sv', 'uk', 'zh_CN', 'zh_TW']
	manual_dir = datadir / 'gnome/help/gnome-system-log' / language
	install_data('help' / language / 'gnome-system-log.xml', 'help' / language / 'legal.xml', install_dir: manual_dir)
	install_subdir('help' / language / 'figures', install_dir: manual_dir)
	custom_target(
		input: 'help' / language / 'gnome-system-log-@0@.omf'.format(language),
		output: '@PLAINNAME@',
		command: [preinstall, manual_dir / 'gnome-system-log.xml', '@INPUT@', '@OUTPUT@'],
		install: true,
		install_dir: datadir / 'omf/gnome-system-log',
	)
endforeach
