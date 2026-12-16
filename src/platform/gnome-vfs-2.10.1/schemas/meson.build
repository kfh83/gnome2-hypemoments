schemas = []
foreach name : [
	'desktop_default_applications',
	'desktop_gnome_url_handlers',
	'system_dns_sd',
	'system_http_proxy',
	'system_smb',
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
