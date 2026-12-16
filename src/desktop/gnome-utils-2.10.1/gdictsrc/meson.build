gdict_cflags = [
	'-DG_LOG_DOMAIN="gdict"',
	'-DDATADIR="@0@"'.format(datadir),
	'-DLIBDIR="@0@"'.format(libdir),
	'-DSYSCONFDIR="@0@"'.format(sysconfdir),
	'-DPREFIX="@0@"'.format(prefix),
	'-DGNOMELOCALEDIR="@0@"'.format(localedir),
]

gdict_deps = gnome_utils_deps + [
	libpanelapplet_dep,
	libgnomeprint_dep,
	libgnomeprintui_dep,
]

libgdict_core = static_library('gdict-core',
	[
		'dict.c',
		'gdict-app.c',
		'gdict-pref.c',
		'gdict-pref-dialog.c',
		'gdict-defbox.c',
		'gdict-speller.c',
		'gdict-about.c',
		'gdict-utils.c',
		'gdict-web-search.c',
	],
	include_directories: [top_inc],
	c_args: gdict_cflags,
	dependencies: gdict_deps,
)

executable('gnome-dictionary',
	'main.c',
	link_with: libgdict_core,
	include_directories: [top_inc],
	c_args: gdict_cflags,
	dependencies: gdict_deps,
	install: true,
	install_rpath: install_rpath,
)

executable('gdict-applet',
	'gdict-applet.c',
	link_with: libgdict_core,
	include_directories: [top_inc],
	c_args: gdict_cflags,
	dependencies: gdict_deps,
	install: true,
	install_dir: libexecdir,
	install_rpath: install_rpath,
)

install_man('gnome-dictionary.1')
install_data('GNOME_GDictApplet.xml', install_dir: datadir / 'gnome-2.0/ui')

i18n.merge_file(
	input: 'gnome-dictionary.desktop.in',
	output: 'gnome-dictionary.desktop',
	type: 'desktop',
	po_dir: '../po',
	install: true,
	install_dir: datadir / 'applications',
)

server_conf = configuration_data()
server_conf.set('LIBEXECDIR', libexecdir)
server_in = configure_file(
	input: 'GNOME_GDictApplet.server.in.in',
	output: 'GNOME_GDictApplet.server.in',
	configuration: server_conf,
)

custom_target(
	input: server_in,
	output: 'GNOME_GDictApplet.server',
	command: [merge_xml, msgfmt, meson.project_source_root() / 'po', '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: libdir / 'bonobo/servers',
)

custom_target(
	input: 'gdict.schemas.in',
	output: 'gdict.schemas',
	command: [merge_xml, msgfmt, meson.project_source_root() / 'po', '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: sysconfdir / 'gconf/schemas',
)

meson.add_install_script(
	install_schemas,
	gconftool.full_path(),
	sysconfdir,
	sysconfdir / 'gconf/schemas/gdict.schemas',
	skip_if_destdir: true,
)

foreach language : ['C', 'ja', 'uk']
	manual_dir = datadir / 'gnome/help/gnome-dictionary' / language
	install_data('help' / language / 'gnome-dictionary.xml', 'help' / language / 'legal.xml', install_dir: manual_dir)
	install_subdir('help' / language / 'figures', install_dir: manual_dir)
	custom_target(
		input: 'help' / language / 'gnome-dictionary-@0@.omf'.format(language),
		output: '@PLAINNAME@',
		command: [preinstall, manual_dir / 'gnome-dictionary.xml', '@INPUT@', '@OUTPUT@'],
		install: true,
		install_dir: datadir / 'omf/gnome-dictionary',
	)
endforeach
