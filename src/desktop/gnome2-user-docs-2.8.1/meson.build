project('gnome2-user-docs',
	version: '2.8.1',
	meson_version: '>= 1.6.0',
)

datadir = get_option('prefix') / get_option('datadir')
preinstall = find_program('scrollkeeper-preinstall')

omf_files = []

subdir('gnome2-user-guide')
subdir('gnome2-accessibility-guide')
subdir('gnome2-system-admin-guide')
subdir('tests')
