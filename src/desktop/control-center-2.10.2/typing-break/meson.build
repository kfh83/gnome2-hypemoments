executable('gnome-typing-monitor',
	'main.c',
	'drwright.c',
	'drw-break-window.c',
	'drw-monitor.c',
	'drw-utils.c',
	'drw-selection.c',
	'eggtrayicon.c',
	'egg-spawn.c',
	c_args: [
		'-DGNOMELOCALEDIR="@0@"'.format(localedir),
		'-DIMAGEDIR="@0@"'.format(pixmapsdir),
	],
	include_directories: root_inc,
	dependencies: [gnomeui_dep, gconf_dep, x11_dep, xext_dep, xss_dep, math_dep],
	install: true,
	install_rpath: install_rpath,
)

install_data(
	'stop.png',
	'bar.png',
	'bar-red.png',
	'bar-green.png',
	'bar-disabled.png',
	'ocean-stripes.png',
	install_dir: pixmapsdir,
)
