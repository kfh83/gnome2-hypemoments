executable('gataxx',
	[
		'ai.c',
		'appbar.c',
		'gtkgridboard.c',
		'menus.c',
		'gataxx.c',
		'properties.c',
	],
	link_with: [libgames_support],
	include_directories: [top_inc, libgames_support_inc],
	c_args: [
		'-DGNOMELOCALEDIR="@0@"'.format(localedir),
		'-DDATADIR="@0@"'.format(datadir),
	],
	dependencies: gnome_games_deps,
	install: true,
	install_rpath: install_rpath,
)

install_data('gataxx.png', install_dir: datadir / 'pixmaps')

i18n.merge_file(
	input: 'gataxx.desktop.in',
	output: 'gataxx.desktop',
	type: 'desktop',
	po_dir: '../po',
	install: true,
	install_dir: datadir / 'applications',
)

configure_file(
	input: 'gataxx.schemas.in',
	output: 'gataxx.schemas',
	copy: true,
	install: true,
	install_dir: sysconfdir / 'gconf/schemas',
)
meson.add_install_script(
	install_schemas,
	gconftool.full_path(),
	sysconfdir,
	sysconfdir / 'gconf/schemas/gataxx.schemas',
	skip_if_destdir: true,
)

manual_dir = datadir / 'gnome/help/gataxx/C'
install_data('help/C/gataxx.xml', 'help/C/legal.xml', install_dir: manual_dir)
install_subdir('help/C/figures', install_dir: manual_dir)
custom_target(
	input: 'help/C/gataxx-C.omf',
	output: '@PLAINNAME@',
	command: [preinstall, manual_dir / 'gataxx.xml', '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: datadir / 'omf/gataxx',
)
