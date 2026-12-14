foreach name : [
	'desktop_default_applications',
	'desktop_gnome_url_handlers',
	'system_dns_sd',
	'system_http_proxy',
	'system_smb',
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
