schemas = []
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
	schemas += custom_target(
		input: name + '.schemas.in',
		output: name + '.schemas',
		command: [merge_command, '--schemas-style'],
		env: {'LC_ALL': 'C.UTF-8'},
		install: true,
		install_dir: sysconfdir / 'gconf/schemas',
	)
endforeach

# A package that installs into a staging folder has to load the schemas on the user's system itself.
meson.add_install_script(
	find_program('install-schemas', 'install_schemas.py', dirs: meson.project_source_root() / '../../../tools'),
	find_program('gconftool-2').full_path(), sysconfdir, schemas,
	skip_if_destdir: true,
)
