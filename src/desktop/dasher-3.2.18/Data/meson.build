install_data('dasher.desktop', install_dir: datadir / 'applications')
install_data('dasher.png', install_dir: datadir / 'icons')
install_data('dasher.schemas', install_dir: sysconfdir / 'gconf/schemas')
meson.add_install_script(
	install_schemas,
	gconftool.full_path(),
	sysconfdir,
	sysconfdir / 'gconf/schemas/dasher.schemas',
	skip_if_destdir: true,
)

install_subdir('system.rc', install_dir: pkgdatadir, strip_directory: true)
install_subdir('Translations',
	install_dir: pkgdatadir,
	strip_directory: true,
	exclude_files: ['README'],
)

foreach lang : ['C', 'eu']
	manual_dir = datadir / 'gnome/help/dasher' / lang
	install_data('Help/Gnome' / lang / 'dasher.xml', 'Help/Gnome' / lang / 'version.xml', install_dir: manual_dir)
	install_subdir('Help/Gnome' / lang / 'figures', install_dir: manual_dir)
	custom_target(
		input: 'Help/Gnome' / lang / 'dasher-@0@.omf'.format(lang),
		output: '@PLAINNAME@',
		command: [preinstall, manual_dir / 'dasher.xml', '@INPUT@', '@OUTPUT@'],
		install: true,
		install_dir: datadir / 'omf/dasher',
	)
endforeach
