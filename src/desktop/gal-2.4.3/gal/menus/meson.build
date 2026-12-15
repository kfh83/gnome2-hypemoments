libgalmenus = static_library('galmenus',
	e_marshal_h,
	'gal-define-views-dialog.c',
	'gal-define-views-model.c',
	'gal-view-collection.c',
	'gal-view-etable.c',
	'gal-view-factory-etable.c',
	'gal-view-factory.c',
	'gal-view-instance-save-as-dialog.c',
	'gal-view-instance.c',
	'gal-view-new-dialog.c',
	'gal-view.c',
	include_directories: gal_inc,
	dependencies: gal_deps,
	c_args: [
		'-DGAL_GLADEDIR="@0@"'.format(gladedir),
		'-DG_LOG_DOMAIN="gal"',
	],
)

install_data(
	'gal-define-views.glade',
	'gal-view-new-dialog.glade',
	'gal-view-instance-save-as-dialog.glade',
	install_dir: gladedir,
)

install_headers(
	'gal-define-views-dialog.h',
	'gal-define-views-model.h',
	'gal-view-collection.h',
	'gal-view-etable.h',
	'gal-view-factory-etable.h',
	'gal-view-factory.h',
	'gal-view-instance-save-as-dialog.h',
	'gal-view-instance.h',
	'gal-view-new-dialog.h',
	'gal-view.h',
	subdir: gal_incdir / 'menus',
)
