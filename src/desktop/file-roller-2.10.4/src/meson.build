subdir('icons')

src_inc = include_directories('.')

fr_marshal = gnome.genmarshal(
	'fr-marshal',
	sources: 'fr-marshal.list',
	prefix: 'fr_marshal',
)

fr_c_args = [
	'-DFR_PREFIX="@0@"'.format(prefix),
	'-DFR_SYSCONFDIR="@0@"'.format(sysconfdir),
	'-DFR_DATADIR="@0@"'.format(datadir),
	'-DFR_LIBDIR="@0@"'.format(libdir),
	'-DPIXMAPSDIR="@0@"'.format(datadir / 'pixmaps'),
	'-DGLADEDIR="@0@"'.format(datadir / 'file-roller/glade'),
	'-DICONDIR="@0@"'.format(datadir / 'file-roller/icons'),
]

fr_core_sources = [
	'file-data.c',
	'file-list.c',
	'file-utils.c',
	'fr-archive.c',
	'fr-command.c',
	'fr-command-ar.c',
	'fr-command-arj.c',
	'fr-command-cfile.c',
	'fr-command-cpio.c',
	'fr-command-iso.c',
	'fr-command-lha.c',
	'fr-command-rar.c',
	'fr-command-rpm.c',
	'fr-command-tar.c',
	'fr-command-unstuff.c',
	'fr-command-zip.c',
	'fr-command-zoo.c',
	'fr-command-7z.c',
	'fr-error.c',
	'fr-process.c',
	'fr-stock.c',
	'gconf-utils.c',
	'gnome-vfs-helpers.c',
	'gtk-utils.c',
	'utf8-fnmatch.c',
]

fr_ui_sources = [
	'actions.c',
	'bookmarks.c',
	'dlg-add-files.c',
	'dlg-add-folder.c',
	'dlg-batch-add.c',
	'dlg-delete.c',
	'dlg-extract.c',
	'dlg-open-with.c',
	'dlg-password.c',
	'dlg-prop.c',
	'eggtreemultidnd.c',
	'main.c',
	'preferences.c',
	'window.c',
]

libfr_core = static_library(
	'fr-core',
	fr_core_sources + fr_marshal,
	include_directories: [root_inc, src_inc],
	c_args: fr_c_args,
	dependencies: fr_deps,
)

executable(
	'file-roller',
	fr_ui_sources + [fr_marshal[1]] + fr_resources,
	include_directories: [root_inc, src_inc],
	c_args: fr_c_args,
	link_with: libfr_core,
	dependencies: fr_deps,
	install: true,
	install_rpath: install_rpath,
)

install_data('file_roller.glade', install_dir: datadir / 'file-roller/glade')
fr_schemas = files('file-roller.schemas')
install_data(fr_schemas, install_dir: sysconfdir / 'gconf/schemas')
