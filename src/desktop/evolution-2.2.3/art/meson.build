install_data(
	'about-box.png',
	'bcg.png',
	'evolution-contacts-mini.png',
	'monkey-16.png',
	'offline.png',
	'online.png',
	'world_map-960.png',
	install_dir: imagesdir,
)

install_data('evolution.png',
	rename: 'evolution-' + base_version + '.png',
	install_dir: datadir / 'pixmaps',
)

install_symlink('evolution.png',
	pointing_to: 'evolution-' + base_version + '.png',
	install_dir: get_option('datadir') / 'pixmaps',
)
