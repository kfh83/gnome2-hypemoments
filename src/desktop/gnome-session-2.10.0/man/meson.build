foreach name : ['default.session.5', 'gnome-session.1']
	configure_file(
		input: name + '.in',
		output: name,
		configuration: {'datadir': datadir},
		install_dir: mandir / 'man' + name.split('.')[-1],
	)
endforeach
install_man('gnome-session-save.1', 'gnome-smproxy.1', 'gnome-wm.1', 'session-properties.1')
