libgal_a11y_etext = static_library('gal-a11y-etext',
	e_marshal_h,
	'gal-a11y-e-text-factory.c',
	'gal-a11y-e-text.c',
	include_directories: a11y_inc,
	dependencies: gal_deps,
	c_args: ['-DG_LOG_DOMAIN="e-text"'],
)

install_headers(
	'gal-a11y-e-text-factory.h',
	'gal-a11y-e-text.h',
	subdir: gal_incdir / 'a11y/e-text',
)
