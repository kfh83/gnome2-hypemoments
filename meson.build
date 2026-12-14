project('gnome-2.10', 'c',
	version: '2.10.2',
	meson_version: '>= 1.3.0',
	default_options: ['buildtype=debugoptimized', 'prefix=/opt/gnome-2.10'],
)

# Each entry under subprojects/ links to a component in src/. A component comes after the ones it uses.
foreach component : [
	'ORBit2',
	'GConf',
	'libbonobo',
	'gnome-mime-data',
	'gnome-vfs',
]
	subproject(component)
endforeach
