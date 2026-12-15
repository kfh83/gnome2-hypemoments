spell_marshal = gnome.genmarshal(
	'gedit-spell-checker-dialog-marshal',
	sources: 'gedit-spell-checker-dialog-marshal.list',
	prefix: 'gedit_marshal',
)

shared_module(
	'spell',
	'spell.c',
	'gedit-spell-checker.c',
	'gedit-spell-checker-dialog.c',
	'gedit-spell-language-dialog.c',
	'gedit-automatic-spell-checker.c',
	spell_marshal,
	include_directories: [root_inc],
	c_args: plugin_c_args,
	dependencies: gedit_deps + [aspell_dep],
	override_options: ['b_lundef=false'],
	install: true,
	install_dir: plugindir,
	install_rpath: install_rpath,
)

install_data('spell-checker.glade2', 'languages-dialog.glade2', install_dir: plugin_gladedir)

custom_target(
	'spell.gedit-plugin',
	input: 'spell.gedit-plugin.desktop.in',
	output: 'spell.gedit-plugin',
	command: [intltool_merge, '--desktop-style', '--utf8', '--quiet', '--cache=@PRIVATE_DIR@/cache', po_dir, '@INPUT@', '@OUTPUT@'],
	env: {'LC_ALL': 'C.UTF-8'},
	install: true,
	install_dir: plugindir,
)
