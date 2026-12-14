applet_schemas = {
	'clock': ['clock'],
	'fish': ['fish'],
	'notification_area': [],
	'wncklet': ['window-list', 'workspace-switcher'],
}
applet_server_files = {
	'clock': 'GNOME_ClockApplet_Factory.server',
	'fish': 'GNOME_FishApplet_Factory.server',
	'notification_area': 'GNOME_NotificationAreaApplet.server',
	'wncklet': 'GNOME_Wncklet_Factory.server',
}
applet_programs = {}
foreach name, server : applet_server_files
	subdir(name)
	custom_target(
		input: configure_file(
			input: name / server + '.in.in',
			output: server + '.in',
			configuration: {'LIBEXECDIR': libexecdir},
		),
		output: server,
		command: [merge_command, '--ba-style'],
		env: merge_env,
		install: true,
		install_dir: serverdir,
	)
	foreach schema : applet_schemas[name]
		schemas += custom_target(
			input: name / schema + '.schemas.in',
			output: schema + '.schemas',
			command: [merge_command, '--schemas-style'],
			env: merge_env,
			install: true,
			install_dir: schemadir,
		)
	endforeach
endforeach
