with_display = find_program('with-display')

test_widget = executable('test-widget',
	'test-widget.c',
	include_directories: top_inc,
	dependencies: [libgtksourceview_dep, gnomevfs_dep, gnomeprintui_dep],
	c_args: [
		'-DDATADIR="' + datadir + '"',
		'-DG_LOG_DOMAIN="GtkSourceView"',
	],
)

testregion = executable('testregion',
	'testregion.c',
	include_directories: top_inc,
	dependencies: [libgtksourceview_dep],
	c_args: [
		'-DDATADIR="' + datadir + '"',
		'-DG_LOG_DOMAIN="GtkSourceView"',
	],
)

test('testregion', with_display, args: [testregion])

test_port = executable('test-port',
	'test-port.c',
	include_directories: top_inc,
	dependencies: [libgtksourceview_dep],
)

test('test-port', with_display, args: [
	test_port,
	meson.project_source_root() / 'gtksourceview/language-specs',
])
