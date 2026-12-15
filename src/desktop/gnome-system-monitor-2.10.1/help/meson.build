preinstall = find_program('scrollkeeper-preinstall')

manual_dir = datadir / 'gnome/help/gnome-system-monitor/C'
install_data('C/gnome-system-monitor.xml', 'C/legal.xml', install_dir: manual_dir)
install_subdir('C/figures', install_dir: manual_dir)
custom_target(
	input: 'C/gnome-system-monitor-C.omf',
	output: '@PLAINNAME@',
	command: [preinstall, manual_dir / 'gnome-system-monitor.xml', '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: datadir / 'omf/gnome-system-monitor',
)
