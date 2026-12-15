a11y_inc = include_directories('.', '..', '../..')

subdir('e-table')
subdir('e-text')

libgal_a11y = library('gal-a11y-' + gal_api_version,
	e_marshal_h,
	'gal-a11y-util.c',
	include_directories: gal_inc,
	link_whole: [
		libgal_a11y_etext,
		libgal_a11y_etable,
	],
	dependencies: gal_deps,
	c_args: ['-DG_LOG_DOMAIN="gal-a11y"'],
	override_options: ['b_lundef=false'],
	version: '0.0.0',
	install: true,
	install_rpath: install_rpath,
)

install_headers(
	'gal-a11y-util.h',
	'gal-a11y-factory.h',
	subdir: gal_incdir / 'a11y',
)
