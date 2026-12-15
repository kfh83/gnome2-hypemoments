cpu_dir_arg = '-DCPU_DIR="/sys/devices/system/cpu"'
applet_programs += {'cpufreq': executable('cpufreq-applet',
	'src/cpufreq-applet.c',
	'src/cpufreq-monitor-cpuinfo.c',
	'src/cpufreq-monitor-factory.c',
	'src/cpufreq-monitor-sysfs.c',
	'src/cpufreq-monitor.c',
	'src/cpufreq-popup.c',
	'src/cpufreq-prefs.c',
	c_args: cpu_dir_arg,
	include_directories: root_inc,
	dependencies: [applet_deps, glade_dep, gio_dep],
	install: true,
	install_dir: libexecdir,
	install_rpath: install_rpath,
)}
glade_files += files('cpufreq-preferences.glade')
schema_files += files('cpufreq-applet.schemas.in')
server_files += files('GNOME_CPUFreqApplet.server.in.in')
ui_files += files('GNOME_CPUFreqApplet.xml')
manuals += {'cpufreq-applet': 'cpufreq/help'}
install_subdir('pixmaps', install_dir: pixmapdir / 'cpufreq-applet', strip_directory: true)
subdir('src/cpufreq-selector')
