gpaui_sources = files(
	'gpa-widget.c',
	'gpa-option-menu.c',
	'gpa-printer-selector.c',
	'gpa-settings-selector.c',
	'gpa-transport-selector.c',
	'gpa-checkbutton.c',
	'gpa-radiobutton.c',
	'gpa-spinbutton.c',
	'gpa-print-to-file.c',
	'gpa-paper-preview-item.c',
	'gpa-tree-viewer.c',
)

libgpaui = static_library('gpaui',
	gpaui_sources,
	c_args: [
		'-DWE_ARE_LIBGNOMEPRINT_INTERNALS',
		'-DGNOMELOCALEDIR="@0@"'.format(localedir),
		'-DBINDIR="@0@"'.format(bindir),
		'-DDATADIR="@0@"'.format(datadir),
	],
	include_directories: [top_inc, include_directories('..')],
	dependencies: gpui_deps,
	pic: true,
)
