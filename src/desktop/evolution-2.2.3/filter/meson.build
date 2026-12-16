filter_marshal = gnome.genmarshal('filter-marshal',
	sources: 'filter-marshal.list',
	prefix: 'filter_marshal',
)

libfilter = shared_library('filter',
	[
		'filter-code.c',
		'filter-colour.c',
		'filter-datespec.c',
		'filter-element.c',
		'filter-file.c',
		'filter-input.c',
		'filter-int.c',
		'filter-label.c',
		'filter-option.c',
		'filter-part.c',
		'filter-rule.c',
		'rule-context.c',
		'rule-editor.c',
	],
	filter_marshal,
	link_with: [libeutil, libemiscwidgets],
	include_directories: [top_inc, include_directories('../e-util'), widgets_misc_inc],
	c_args: [
		'-DFILTER_GLADEDIR="' + gladedir + '"',
		'-DG_LOG_DOMAIN="filter"',
	],
	dependencies: common_deps,
	install: true,
	install_dir: privlibdir,
	install_rpath: install_rpath,
)

install_data('filter.glade', install_dir: gladedir)
install_data('filter-errors.xml', install_dir: errordir)
