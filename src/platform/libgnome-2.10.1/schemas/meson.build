foreach name : [
	'desktop_gnome_accessibility_keyboard',
	'desktop_gnome_accessibility_startup',
	'desktop_gnome_applications_browser',
	'desktop_gnome_applications_help_viewer',
	'desktop_gnome_applications_terminal',
	'desktop_gnome_applications_window_manager',
	'desktop_gnome_background',
	'desktop_gnome_file_views',
	'desktop_gnome_interface',
	'desktop_gnome_lockdown',
	'desktop_gnome_peripherals_keyboard',
	'desktop_gnome_peripherals_mouse',
	'desktop_gnome_sound',
	'desktop_gnome_thumbnailers',
	'desktop_gnome_typing_break',
]
	custom_target(
		input: name + '.schemas.in',
		output: name + '.schemas',
		command: [merge_command, '--schemas-style'],
		env: {'LC_ALL': 'C.UTF-8'},
		install: true,
		install_dir: sysconfdir / 'gconf/schemas',
	)
endforeach
