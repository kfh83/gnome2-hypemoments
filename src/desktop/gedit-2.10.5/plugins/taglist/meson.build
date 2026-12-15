taglistdir = datadir / 'gedit-2/taglist'

shared_module(
	'taglist',
	'gedit-taglist-plugin-parser.c',
	'gedit-taglist-plugin-window.c',
	'gedit-taglist-plugin.c',
	include_directories: [root_inc],
	c_args: plugin_c_args + ['-DGEDIT_TAGLIST_DIR="@0@"'.format(taglistdir + '/')],
	dependencies: gedit_deps,
	override_options: ['b_lundef=false'],
	install: true,
	install_dir: plugindir,
	install_rpath: install_rpath,
)

foreach tag : ['HTML', 'Latex', 'XSLT']
	custom_target(
		'@0@.tags'.format(tag),
		input: '@0@.tags.xml.in'.format(tag),
		output: '@0@.tags'.format(tag),
		command: [intltool_merge, '--xml-style', '--utf8', '--quiet', '--cache=@PRIVATE_DIR@/cache', po_dir, '@INPUT@', '@OUTPUT@'],
		env: {'LC_ALL': 'C.UTF-8'},
		install: true,
		install_dir: taglistdir,
	)
endforeach

custom_target(
	'taglist.gedit-plugin',
	input: 'taglist.gedit-plugin.desktop.in',
	output: 'taglist.gedit-plugin',
	command: [intltool_merge, '--desktop-style', '--utf8', '--quiet', '--cache=@PRIVATE_DIR@/cache', po_dir, '@INPUT@', '@OUTPUT@'],
	env: {'LC_ALL': 'C.UTF-8'},
	install: true,
	install_dir: plugindir,
)
