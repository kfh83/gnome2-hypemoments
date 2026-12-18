project('gnome-2.10', 'c',
	version: '2.10.2',
	meson_version: '>= 1.3.0',
	default_options: ['buildtype=release', 'prefix=/usr/local'],
)

# Runs a test with TEST_FOLDER set to a temporary folder, which it deletes afterwards.
meson.override_find_program('in-folder', files('tools/in_folder.py'))
# Runs a test on a display of its own, so no window appears on the user's.
meson.override_find_program('with-display', files('tools/with_display.py'))
# Adds the translations to an XML file.
meson.override_find_program('merge-xml', files('tools/merge_xml.py'))

# Loads installed schemas into the system-wide GConf defaults.
meson.override_find_program('install-schemas', files('tools/install_schemas.py'))

if get_option('b_sanitize') != 'none'
	# GLib-style code calls callbacks through pointers of another function type on purpose.
	add_global_arguments('-fno-sanitize=function', language: ['c', 'cpp'])
	# A sanitized shared library gets the sanitizer runtime from the program that loads it, so its references to
	# the runtime stay undefined at link time.
	add_global_link_arguments('-Wl,-z,undefs', language: ['c', 'cpp'])
endif

# Each entry under subprojects/ links to a component in src/, or to a library of this project in lib/. A component
# comes after the ones it uses.
all_components = [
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
	'libsoup',
	'evolution-data-server',
	'gnome-icon-theme',
	'gtk-engines',
	'gnome-themes',
	'gnome-themes-extras',
	'scrollkeeper',
	'gnome-desktop',
	'libwnck',
	'gnome-backgrounds',
	'gnome-audio',
	'gnome-menus',
	'gnome-panel',
	'gnome-session',
	'vte',
	'gnome-terminal',
	'gnome-applets',
	'eel',
	'nautilus',
	'nautilus-open-terminal',
	'metacity',
	'gnome-doc-utils',
	'mozilla',
	'yelp',
	'control-center',
	'gnome2-user-docs',
	'libgnomeprint',
	'libgnomeprintui',
	'gal',
	'gtkhtml',
	'gtksourceview',
	'at-spi',
	'libgail-gnome',
	'gdm',
	'eog',
	'gthumb',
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
	'rhythmbox',
	'sound-juicer',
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
	'epiphany',
	'epiphany-extensions',
]

requested_components = get_option('components')
if 'all' in requested_components
	enabled_components = all_components
else
	enabled_components = []
	foreach component : all_components
		if component in requested_components
			enabled_components += component
		endif
	endforeach
endif

foreach component : enabled_components
	if component == 'gnome-panel' and 'evolution-data-server' not in enabled_components
		subproject(component, default_options: ['eds=disabled'])
	elif component == 'gdm'
		subproject(component, default_options: [
			'init_system=' + get_option('init_system'),
			'pam_distro=' + get_option('pam_distro'),
		])
	else
		subproject(component)
	endif
endforeach

summary({
	'Enabled components': '@0@ / @1@'.format(enabled_components.length(), all_components.length()),
	'Init system': get_option('init_system'),
	'PAM style': get_option('pam_distro'),
}, section: 'GNOME 2.10 Configuration')

meson.add_install_script(
	files('tools/update_desktop_cache.py'),
	get_option('datadir'),
	skip_if_destdir: true,
)
