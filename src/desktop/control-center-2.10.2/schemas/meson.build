foreach name : [
	'apps_gnome_settings_daemon_screensaver',
	'apps_gnome_settings_daemon_default_editor',
	'desktop_gnome_peripherals_keyboard_xkb',
	'apps_gnome_settings_daemon_keybindings',
]
	schema_target = custom_target(name + '.schemas',
		input: name + '.schemas.in',
		output: name + '.schemas',
		command: [merge_command, '--schemas-style'],
		env: merge_env,
		install: true,
		install_dir: schemadir,
	)
	schemas += schema_target
	if name == 'apps_gnome_settings_daemon_default_editor'
		default_editor_schema_target = schema_target
	endif
endforeach

# Shipped with inline translations and no .schemas.in template.
install_data('desktop_gnome_font_rendering.schemas', install_dir: schemadir)
schemas += files('desktop_gnome_font_rendering.schemas')
