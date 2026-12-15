with_display = find_program('with-display')
in_folder = find_program('in-folder')

test_port = executable('test-port',
	[
		'test-port.c',
		'../gnome-screenshot/screenshot-shadow.c',
		'../gnome-screenshot/gnome-egg-xfer-dialog.c',
		screenshot_resources,
	],
	include_directories: [top_inc, include_directories('../gnome-screenshot')],
	dependencies: [gtk_dep, libgnomeui_dep, m_dep],
)

test('port',
	with_display,
	args: [in_folder, test_port],
	suite: 'gnome-utils',
)
