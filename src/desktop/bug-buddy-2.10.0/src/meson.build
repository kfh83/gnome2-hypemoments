buddydir = datadir / 'bug-buddy'

bb_marshal = gnome.genmarshal('bb-marshal',
	sources: 'bb-marshal.list',
	prefix: '_bb_marshal',
)

bb_cflags = [
	'-DGNOMELOCALEDIR="@0@"'.format(localedir),
	'-DBUDDY_DATADIR="@0@"'.format(buddydir),
	'-DBUDDY_ICONDIR="@0@"'.format(datadir / 'pixmaps'),
	'-DREAL_DATADIR="@0@"'.format(datadir),
	'-DMENU_I_KNOW_THIS_IS_UNSTABLE',
	'-D_GNU_SOURCE',
]

bb_lib = static_library('bug-buddy-core',
	[
		bb_marshal,
		'md5-utils.c',
		'bugzilla.c',
		'cell-renderer-uri.c',
		'config.c',
		'gdb-buddy.c',
		'distribution.c',
		'save-buddy.c',
		'signal-buddy.c',
		'united-states-of-bug-buddy.c',
	],
	include_directories: [top_inc],
	c_args: bb_cflags,
	dependencies: bug_buddy_deps,
)

executable('bug-buddy',
	['bug-buddy.c', bb_marshal[1]],
	link_with: bb_lib,
	include_directories: [top_inc],
	c_args: bb_cflags,
	dependencies: bug_buddy_deps,
	export_dynamic: true,
	install: true,
	install_rpath: install_rpath,
)

executable('gnome-crash',
	'gnome-crash.c',
	include_directories: [top_inc],
	c_args: bb_cflags,
	dependencies: [libgnomeui_dep],
	install: false,
)

keys_conf = configuration_data()
keys_conf.set('icondir', datadir / 'pixmaps')
configure_file(
	input: 'bug-buddy.keys.in',
	output: 'bug-buddy.keys',
	configuration: keys_conf,
	install: true,
	install_dir: datadir / 'mime-info',
)

install_data('bug-buddy.applications', install_dir: datadir / 'application-registry')
install_data('bug-buddy.glade', 'gdb-cmd', install_dir: buddydir)

desktop_conf = configuration_data()
desktop_conf.set('VERSION', meson.project_version())

foreach name : ['bug-buddy', 'bug-buddy-core']
	desktop_in = configure_file(
		input: '@0@.desktop.in.in'.format(name),
		output: '@0@.desktop.in'.format(name),
		configuration: desktop_conf,
	)
	i18n.merge_file(
		input: desktop_in,
		output: '@0@.desktop'.format(name),
		type: 'desktop',
		po_dir: '../po',
		install: true,
		install_dir: datadir / 'applications',
	)
endforeach
