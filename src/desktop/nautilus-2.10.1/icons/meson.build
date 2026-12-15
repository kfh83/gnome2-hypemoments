install_data(
	'Search.png',
	'audio.png',
	'backgrounds.png',
	'chit_frame.png',
	'colors.png',
	'emblems.png',
	'knob.png',
	'nautilus-desktop.png',
	'nautilus-launch-icon.png',
	'nautilus-mini-logo.png',
	'nautilus-server-connect.png',
	'nautilus-file-management-properties.png',
	'note-indicator.png',
	'side_bar_image.png',
	'text-selection-frame.png',
	'thumbnail_frame.png',
	'erase.png',
	install_dir: pixmapdir,
)
foreach theme : ['crux_eggplant', 'crux_teal', 'default', 'gnome', 'sierra', 'tahoe']
	install_subdir(theme, install_dir: pixmapdir, exclude_files: ['Makefile.am', 'Makefile.in'])
endforeach
