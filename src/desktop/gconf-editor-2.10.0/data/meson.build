subdir('icons')

desktop_in = configure_file(
	input: 'gconf-editor.desktop.in.in',
	output: 'gconf-editor.desktop.in',
	configuration: {'VERSION': meson.project_version()},
)
i18n.merge_file(
	input: desktop_in,
	output: 'gconf-editor.desktop',
	type: 'desktop',
	po_dir: po_dir,
	install: true,
	install_dir: datadir / 'applications',
)

gce_schemas = custom_target(
	'gconf-editor.schemas',
	input: 'gconf-editor.schemas.in',
	output: 'gconf-editor.schemas',
	command: [
		intltool_merge, '--schemas-style', '--utf8', '--quiet',
		'--cache=@PRIVATE_DIR@/cache',
		po_dir, '@INPUT@', '@OUTPUT@',
	],
	env: {'LC_ALL': 'C.UTF-8'},
	install: true,
	install_dir: sysconfdir / 'gconf/schemas',
)
