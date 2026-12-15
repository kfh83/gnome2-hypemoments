zenity_cflags = [
	'-DGNOMELOCALEDIR="@0@"'.format(localedir),
	'-DZENITY_DATADIR="@0@"'.format(datadir / 'zenity'),
]

zenity_core_sources = [
	'option.c',
	'calendar.c',
	'msg.c',
	'fileselection.c',
	'entry.c',
	'text.c',
	'progress.c',
	'tree.c',
	'notification.c',
	'eggtrayicon.c',
	'about.c',
	'util.c',
]

libzenity_core = static_library('zenity-core',
	zenity_core_sources,
	include_directories: [top_inc],
	c_args: zenity_cflags,
	dependencies: zenity_deps,
)

zenity_exe = executable('zenity',
	'main.c',
	link_with: libzenity_core,
	include_directories: [top_inc],
	c_args: zenity_cflags,
	dependencies: zenity_deps,
	install: true,
	install_rpath: install_rpath,
)

perl = find_program('perl')
gdialog_conf = configuration_data()
gdialog_conf.set('PERL', perl.full_path())
configure_file(
	input: 'gdialog.in',
	output: 'gdialog',
	configuration: gdialog_conf,
	install: true,
	install_dir: get_option('bindir'),
	install_mode: 'rwxr-xr-x',
)

install_data('zenity.glade', install_dir: datadir / 'zenity')
