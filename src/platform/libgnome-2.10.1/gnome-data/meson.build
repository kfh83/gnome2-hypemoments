foreach name : ['gnome-2', 'gtk-events-2']
	custom_target(
		input: name + '.soundlist.in',
		output: name + '.soundlist',
		command: [merge_command, '--desktop-style'],
		env: {'LC_ALL': 'C.UTF-8'},
		install: true,
		install_dir: sysconfdir / 'sound/events',
	)
endforeach
