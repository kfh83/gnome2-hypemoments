shell_inc = include_directories('.')

e_shell_marshal = gnome.genmarshal('e-shell-marshal',
	sources: 'e-shell-marshal.list',
	prefix: 'e_shell_marshal',
)

libfoldertree = static_library('foldertree',
	[
		'e-folder.c',
		'e-folder-creation-dialog.c',
		'e-folder-dnd-bridge.c',
		'e-folder-misc-dialogs.c',
		'e-folder-selection-dialog.c',
		'e-folder-tree.c',
		'e-folder-type-registry.c',
		'e-storage-set.c',
		'e-storage-set-view.c',
		'e-storage.c',
	],
	e_shell_marshal,
	include_directories: [top_inc, shell_inc],
	c_args: [
		'-DG_LOG_DOMAIN="evolution-exchange-shell"',
		'-DCONNECTOR_ETSPECDIR="' + etspecdir + '"',
		'-DCONNECTOR_GLADEDIR="' + gladedir + '"',
		'-DEVOLUTION_IMAGESDIR="' + evo_imagesdir + '"',
	],
	dependencies: exchange_storage_deps,
)

install_data('e-storage-set-view.etspec', install_dir: etspecdir)
install_data(
	'e-folder-creation-dialog.glade',
	'e-foreign-folder-dialog.glade',
	install_dir: gladedir,
)
