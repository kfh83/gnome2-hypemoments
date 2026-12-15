pulse_dep = [dependency('libpulse'), dependency('libpulse-mainloop-glib')]

applet_programs += {'mixer': executable('mixer_applet2',
	'applet.c',
	'dock.c',
	'load.c',
	'mixer.c',
	'preferences.c',
	include_directories: root_inc,
	dependencies: [applet_deps, pulse_dep],
	install: true,
	install_dir: libexecdir,
	install_rpath: install_rpath,
)}
schema_files += files('mixer.schemas.in')
server_files += files('GNOME_MixerApplet.server.in.in')
ui_files += files('GNOME_MixerApplet.xml')
manuals += {'mixer_applet2': 'mixer/docs'}
