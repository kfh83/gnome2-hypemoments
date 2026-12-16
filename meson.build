project('gnome-2.10', 'c',
	version: '2.10.2',
	meson_version: '>= 1.3.0',
	default_options: ['buildtype=debugoptimized', 'prefix=/opt/gnome-2.10'],
)

# Runs a test with TEST_FOLDER set to a temporary folder, which it deletes afterwards.
meson.override_find_program('in-folder', files('tools/in_folder.py'))
# Runs a test on a display of its own, so no window appears on the user's.
meson.override_find_program('with-display', files('tools/with_display.py'))
# Adds the translations to an XML file.
meson.override_find_program('merge-xml', files('tools/merge_xml.py'))

# Loads installed schemas into the system-wide GConf defaults.
meson.override_find_program('install-schemas', files('tools/install_schemas.py'))

# Each entry under subprojects/ links to a component in src/, or to a library of this project in lib/. A component
# comes after the ones it uses.
foreach component : [
	'gnome-compat',
	'ORBit2',
	'GConf',
	'libbonobo',
	'gnome-mime-data',
	'gnome-vfs',
	'libglade',
	'libgnome',
	'libbonoboui',
	'gnome-keyring',
	'libgnomeui',
	'gnome-icon-theme',
	'gtk-engines',
	'gnome-themes',
	'scrollkeeper',
	'gnome-desktop',
	'libwnck',
	'gnome-backgrounds',
	'gnome-menus',
	'gnome-panel',
	'gnome-session',
	'gnome-terminal',
	'gnome-applets',
	'eel',
	'nautilus',
	'metacity',
	'gnome-doc-utils',
	'libgtkhtml',
	'mozilla',
	'yelp',
	'control-center',
	'gnome2-user-docs',
	'libgnomeprint',
	'libgnomeprintui',
	'gal',
	'gtkhtml',
	'libsoup',
	'gtksourceview',
	'at-spi',
	'libgail-gnome',
	'gdm',
	'evolution-data-server',
	'eog',
	'gedit',
	'file-roller',
	'gconf-editor',
	'gcalctool',
	'gucharmap',
	'zenity',
	'bug-buddy',
	'gnome-system-monitor',
	'gnome-netstatus',
	'gnome-nettool',
	'vino',
	'nautilus-cd-burner',
	'ggv',
	'gnome-utils',
	'gpdf',
	'gnome-media',
	'totem',
	'gnome-games',
	'evolution-webcal',
	'gnome-volume-manager',
	'system-tools-backends',
	'gnome-speech',
	'gnome-mag',
	'dasher',
	'gok',
	'gnopernicus',
	'gnome-system-tools',
	'evolution',
	'ximian-connector',
]
	subproject(component)
endforeach
