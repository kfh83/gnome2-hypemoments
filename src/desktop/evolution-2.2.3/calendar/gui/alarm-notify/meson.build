executable('evolution-alarm-notify',
	[
		'alarm.c',
		'alarm-notify.c',
		'alarm-notify-dialog.c',
		'alarm-queue.c',
		'config-data.c',
		'notify-main.c',
		'util.c',
	],
	shell_idl[0],
	cal_idl,
	link_with: [
		libevolution_calendarprivate,
		libeshell,
		libemiscwidgets,
		libeutil,
	],
	include_directories: [
		top_inc, shell_inc, cal_idl_inc,
		include_directories('..'),
		include_directories('../..'),
		include_directories('../../../widgets'),
		widgets_misc_inc,
	],
	c_args: [
		'-DG_LOG_DOMAIN="evolution-alarm-notify"',
		'-DEVOLUTION_DATADIR="' + datadir + '"',
		'-DEVOLUTION_GLADEDIR="' + gladedir + '"',
		'-DEVOLUTION_IMAGESDIR="' + imagesdir + '"',
		'-DEVOLUTION_LIBEXECDIR="' + privlibexecdir + '"',
		'-DEVOLUTION_LOCALEDIR="' + localedir + '"',
		'-DEVOLUTION_UIDIR="' + evolutionuidir + '"',
		'-DPREFIX="' + prefix + '"',
	],
	dependencies: common_deps,
	install: true,
	install_dir: privlibexecdir,
	install_rpath: install_rpath,
)

install_data('alarm-notify.glade', install_dir: gladedir)

alarm_server_in = configure_file(
	input: 'GNOME_Evolution_Calendar_AlarmNotify.server.in.in',
	output: 'GNOME_Evolution_Calendar_AlarmNotify.server.in',
	configuration: server_conf,
)
custom_target('GNOME_Evolution_Calendar_AlarmNotify.server',
	input: alarm_server_in,
	output: 'GNOME_Evolution_Calendar_AlarmNotify_' + base_version + '.server',
	command: [intltool_merge, '-o', '-u', '-q', po_dir, '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: serverdir,
)
