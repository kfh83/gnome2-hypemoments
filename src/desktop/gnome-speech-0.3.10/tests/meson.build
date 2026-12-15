in_folder = find_program('in-folder')

test_port = executable('test-port',
	['test-port.c', speech_corba[0]],
	link_with: [libgnomespeech],
	include_directories: [top_inc],
	dependencies: gnome_speech_deps,
)

test('port',
	in_folder,
	args: [test_port],
	suite: 'gnome-speech',
)
