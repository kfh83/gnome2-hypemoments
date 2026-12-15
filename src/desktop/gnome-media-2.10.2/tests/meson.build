with_display = find_program('with-display')
in_folder = find_program('in-folder')
run_with_gconfd = find_program('run-with-gconfd')
gconfd = find_program('gconfd-2')

test_port = executable('test-port',
	['test-port.c', '../vu-meter/gtkled.c', '../vu-meter/gtkledbar.c'],
	include_directories: [top_inc, include_directories('../vu-meter')],
	dependencies: [libgnome_media_profiles_dep, gst_dep, gtk_dep],
)

test('port',
	run_with_gconfd,
	args: [gconfd, gconftool, with_display, in_folder, test_port],
	suite: 'gnome-media',
)
