file_manager_lib = static_library('nautilus-file-manager',
	'fm-desktop-icon-view.c',
	'fm-directory-view.c',
	'fm-ditem-page.c',
	'fm-error-reporting.c',
	'fm-icon-container.c',
	'fm-icon-view.c',
	'fm-list-model.c',
	'fm-list-view.c',
	'fm-properties-window.c',
	'fm-tree-model.c',
	'fm-tree-view.c',
	c_args: ['-DDATADIR="@0@"'.format(datadir), '-DNAUTILUS_DATADIR="@0@"'.format(pkgdatadir)],
	include_directories: [root_inc, cut_n_paste_inc],
	dependencies: private_dep,
)

install_data(
	'nautilus-desktop-icon-view-ui.xml',
	'nautilus-directory-view-ui.xml',
	'nautilus-icon-view-ui.xml',
	'nautilus-list-view-ui.xml',
	install_dir: uidir,
)
