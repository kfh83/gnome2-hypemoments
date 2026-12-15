applet_programs += {'multiload': executable('multiload-applet-2',
	'autoscaler.c',
	'cpuload.c',
	'diskload.c',
	'linux-proc.c',
	'load-graph.c',
	'loadavg.c',
	'main.c',
	'memload.c',
	'netload.c',
	'properties.c',
	'swapload.c',
	include_directories: root_inc,
	dependencies: [applet_deps, gtop_dep],
	install: true,
	install_dir: libexecdir,
	install_rpath: install_rpath,
)}
icon_files += files('gnome-cpu.png')
schema_files += files('multiload.schemas.in')
server_files += files('GNOME_MultiLoadApplet_Factory.server.in.in')
ui_files += files('GNOME_MultiloadApplet.xml')
manuals += {'multiload': 'multiload/docs'}
