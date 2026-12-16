themedir = datadir / 'themes' / 'Gorilla'
icondir = datadir / 'icons' / 'Gorilla'

i18n.merge_file(
	input: 'index.theme.in',
	output: 'index.theme',
	type: 'desktop',
	po_dir: po_dir,
	install: true,
	install_dir: themedir,
)

install_data('gtk-2.0/gtkrc', install_dir: themedir / 'gtk-2.0')
configure_file(
	input: 'gtk-2.0/iconrc.in',
	output: 'iconrc',
	configuration: iconrc_conf,
	install: true,
	install_dir: themedir / 'gtk-2.0',
)

install_subdir('metacity-1', install_dir: themedir)
subdir('icons')
install_data('gtk/gtkrc', install_dir: themedir / 'gtk')
