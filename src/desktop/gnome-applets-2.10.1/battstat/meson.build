applet_programs += {'battstat': executable('battstat-applet-2',
	'battstat_applet.c',
	'power-management.c',
	'properties.c',
	'upower.c',
	c_args: '-DG_LOG_DOMAIN="battstat_applet"',
	include_directories: root_inc,
	dependencies: [applet_deps, glade_dep, gio_dep],
	install: true,
	install_dir: libexecdir,
	install_rpath: install_rpath,
)}
glade_files += files('battstat_applet.glade')
schema_files += files('battstat.schemas.in')
server_files += files('GNOME_BattstatApplet.server.in.in')
ui_files += files('GNOME_BattstatApplet.xml')
manuals += {'battstat': 'battstat/docs'}
custom_target(
	input: 'sounds/battstat_applet.soundlist.in',
	output: '@BASENAME@',
	command: [merge_command, '--desktop-style'],
	env: merge_env,
	install: true,
	install_dir: sysconfdir / 'sound/events',
)
