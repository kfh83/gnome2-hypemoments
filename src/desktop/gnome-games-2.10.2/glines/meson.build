executable('glines',
	['glines.c'],
	link_with: [libgames_support],
	include_directories: [top_inc, libgames_support_inc],
	c_args: [
		'-DDATADIR="@0@"'.format(datadir),
		'-DGNOMELOCALEDIR="@0@"'.format(localedir),
	],
	dependencies: gnome_games_deps,
	install: true,
	install_rpath: install_rpath,
)

install_data('balls.svg', 'shapes.svg', install_dir: datadir / 'pixmaps/glines')
install_data('glines.png', install_dir: datadir / 'pixmaps')

i18n.merge_file(
	input: 'glines.desktop.in',
	output: 'glines.desktop',
	type: 'desktop',
	po_dir: '../po',
	install: true,
	install_dir: datadir / 'applications',
)

configure_file(
	input: 'glines.schemas.in',
	output: 'glines.schemas',
	copy: true,
	install: true,
	install_dir: sysconfdir / 'gconf/schemas',
)
meson.add_install_script(
	install_schemas,
	gconftool.full_path(),
	sysconfdir,
	sysconfdir / 'gconf/schemas/glines.schemas',
	skip_if_destdir: true,
)

manual_dir = datadir / 'gnome/help/glines/C'
install_data('help/C/glines.xml', 'help/C/legal.xml', install_dir: manual_dir)
install_subdir('help/C/figures', install_dir: manual_dir)
custom_target(
	input: 'help/C/glines-C.omf',
	output: '@PLAINNAME@',
	command: [preinstall, manual_dir / 'glines.xml', '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: datadir / 'omf/glines',
)
