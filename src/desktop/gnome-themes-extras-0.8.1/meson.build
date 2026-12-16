project('gnome-themes-extras',
	version: '0.8.1',
	meson_version: '>= 1.6.0',
)

i18n = import('i18n')

datadir = get_option('prefix') / get_option('datadir')
po_dir = meson.current_source_dir() / 'po'

iconrc_conf = configuration_data()
iconrc_conf.set('DATADIR', datadir)

foreach t : ['Amaranth', 'Gorilla', 'Lush', 'Nuvola', 'Wasp']
	current_theme = t
	subdir(t)
endforeach

install_subdir('Nuvola-old/metacity-1', install_dir: datadir / 'themes/Nuvola-old')

subdir('po')
