project('gnome-themes',
	version: '2.10.2',
	meson_version: '>= 1.6.0',
)

fs = import('fs')
i18n = import('i18n')

prefix = get_option('prefix')
data_dir = prefix / get_option('datadir')
theme_dir = data_dir / 'themes'
icon_dir = data_dir / 'icons'

# The engines that draw the themes
gtk_engines_dep = dependency('gtk-engines-2', version: '>= 2.5.0')

translated = {
	'type': 'desktop',
	'install': true,
}

# Icon sizes of the themes with large print
icon_sizes = []
foreach name, size : {
	'mini-commander-icon': '24,24',
	'print-manager': '64,64',
	'panel-button': '32,32',
	'gtk-dnd': '48,48',
	'gtk-menu': '32,32',
	'panel-menu': '48,48',
	'gtk-large-toolbar': '48,48',
	'gtk-small-toolbar': '32,32',
	'gtk-button': '32,32',
	'gtk-dialog': '64,64',
}
	icon_sizes += name + '=' + size
endforeach

large_print_fonts = {
	'LARGEPRINT_FONT': 'sans 18',
	'LARGEPRINT_DESKTOP_FONT': 'sans 18',
	'LARGEPRINT_MONOSPACE_FONT': 'monospace 18',
}

gtkrc_parts = {
	'theme_dir': theme_dir,
	'LARGEPRINT_ICON_SIZES': ':'.join(icon_sizes),
	'gtk_stock_icons_rc': fs.read('common/gtk-stock-icons.rc'),
	'panel_stock_icons_rc': fs.read('common/panel-stock-icons.rc'),
	'media_stock_icons_rc': fs.read('common/media-stock-icons.rc'),
}

# Accessible themes
foreach theme : ['HighContrast', 'HighContrastInverse', 'HighContrastLargePrint', 'HighContrastLargePrintInverse', 'LargePrint',
	'LowContrast', 'LowContrastLargePrint']
	subdir(theme)
	install_data(theme / 'icons/index.theme', install_dir: icon_dir / theme)
	if fs.is_dir(theme / 'pixmaps')
		install_subdir(theme / 'pixmaps', install_dir: theme_dir / theme)
	endif
	if fs.is_dir(theme / 'icons/48x48')
		install_subdir(theme / 'icons/48x48', install_dir: icon_dir / theme, exclude_files: ['apps/symlinks.dat', 'devices/symlinks.dat',
			'filesystems/symlinks.dat', 'mimetypes/symlinks.dat'])
	endif
endforeach

# Icons with several names. A line of the table holds the icon and its other names.
foreach theme : ['HighContrastLargePrint', 'HighContrastLargePrintInverse']
	foreach category : ['apps', 'devices', 'filesystems', 'mimetypes']
		foreach line : fs.read(theme / 'icons/48x48' / category / 'symlinks.dat').splitlines()
			if line.contains(':') and not line.startswith('#')
				icon = line.split(':')[0]
				foreach name : line.split(':')[1].split()
					install_symlink(name, pointing_to: icon, install_dir: icon_dir / theme / '48x48' / category)
				endforeach
			endif
		endforeach
	endforeach
endforeach

# Sets of a GTK, an icon and a window theme
foreach theme : ['Crux', 'Glider', 'Grand-Canyon', 'Mist', 'Ocean-Dream', 'Simple', 'Smokey-Blue', 'Traditional']
	subdir('desktop-themes' / theme)
endforeach

foreach theme : ['Glider', 'Grand-Canyon', 'Simple', 'Smokey-Blue']
	install_subdir('gtk-themes' / theme, install_dir: theme_dir / theme / 'gtk-2.0', strip_directory: true)
endforeach

foreach theme : ['Crux', 'Flat-Blue', 'Sandy', 'Smokey-Blue', 'Smokey-Red']
	subdir('icon-themes' / theme)
	install_subdir('icon-themes' / theme, install_dir: icon_dir, exclude_files: ['index.theme.in', 'meson.build'])
endforeach

foreach theme : ['Glider', 'Mist', 'Sandwish', 'Smokey']
	install_subdir('metacity-themes' / theme, install_dir: theme_dir / theme / 'metacity-1', strip_directory: true)
endforeach

subdir('po')
subdir('tests')
