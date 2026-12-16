gsearchtool_cflags = [
	'-DGNOMELOCALEDIR="@0@"'.format(localedir),
	'-DLOCALEDIR="@0@"'.format(localedir),
	'-DDATADIR="@0@"'.format(datadir),
]

executable('gnome-search-tool',
	[
		'gsearchtool-spinner.c',
		'gsearchtool-support.c',
		'gsearchtool-callbacks.c',
		'gsearchtool.c',
	],
	include_directories: [top_inc],
	c_args: gsearchtool_cflags,
	dependencies: gnome_utils_deps + [gnome_vfs_dep, gnome_desktop_dep],
	install: true,
	install_rpath: install_rpath,
)

install_man('gnome-search-tool.1')

i18n.merge_file(
	input: 'gnome-search-tool.desktop.in',
	output: 'gnome-search-tool.desktop',
	type: 'desktop',
	po_dir: '../po',
	install: true,
	install_dir: datadir / 'applications',
)

custom_target(
	input: 'gnome-search-tool.schemas.in',
	output: 'gnome-search-tool.schemas',
	command: [merge_xml, msgfmt, meson.project_source_root() / 'po', '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: sysconfdir / 'gconf/schemas',
)

meson.add_install_script(
	install_schemas,
	gconftool.full_path(),
	sysconfdir,
	sysconfdir / 'gconf/schemas/gnome-search-tool.schemas',
	skip_if_destdir: true,
)

foreach language : ['C', 'es', 'fr', 'it', 'ja', 'ko', 'sv', 'uk', 'zh_CN', 'zh_HK', 'zh_TW']
	manual_dir = datadir / 'gnome/help/gnome-search-tool' / language
	install_data('help' / language / 'gnome-search-tool.xml', 'help' / language / 'legal.xml', install_dir: manual_dir)
	install_subdir('help' / language / 'figures', install_dir: manual_dir)
	custom_target(
		input: 'help' / language / 'gnome-search-tool-@0@.omf'.format(language),
		output: '@PLAINNAME@',
		command: [preinstall, manual_dir / 'gnome-search-tool.xml', '@INPUT@', '@OUTPUT@'],
		install: true,
		install_dir: datadir / 'omf/gnome-search-tool',
	)
endforeach
