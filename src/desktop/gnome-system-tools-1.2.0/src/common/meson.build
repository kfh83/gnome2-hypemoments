common_inc = include_directories('.')

libsetuptool = static_library('setuptool',
	'gst-xml.c',
	'text.c',
	'gst-widget.c',
	'gst-dialog.c',
	'gst-tool.c',
	'gst-report-hook.c',
	'gst-report-line.c',
	'gst-platform.c',
	'gst-ui.c',
	'gst-util.c',
	'gst-conf.c',
	'gst-auth.c',
	'gst-filter.c',
	include_directories: [top_inc, common_inc],
	c_args: gst_c_args,
	dependencies: gst_deps,
)

libsetuptool_dep = declare_dependency(
	link_with: libsetuptool,
	include_directories: [top_inc, common_inc],
	dependencies: gst_deps,
)
