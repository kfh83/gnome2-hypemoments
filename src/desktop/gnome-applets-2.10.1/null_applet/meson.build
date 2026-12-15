applet_programs += {'null_applet': executable('null_applet',
	'null_applet.c',
	include_directories: root_inc,
	dependencies: [applet_deps],
	install: true,
	install_dir: libexecdir,
	install_rpath: install_rpath,
)}
server_files += files('GNOME_NullApplet_Factory.server.in.in')
foreach name : ['GNOME_CDPlayerApplet', 'GNOME_MailcheckApplet_Factory', 'GNOME_Panel_WirelessApplet']
	custom_target(
		input: name + '.server.in',
		output: '@BASENAME@',
		command: [merge_command, '--ba-style'],
		env: merge_env,
		install: true,
		install_dir: serverdir,
	)
endforeach
