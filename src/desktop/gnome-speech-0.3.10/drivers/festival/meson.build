executable('festival-synthesis-driver',
	[
		'festivalsynthesisdriver.c',
		'festivalspeaker.c',
		speech_corba[0],
	],
	link_with: [libgnomespeech],
	include_directories: [top_inc, include_directories('../../gnome-speech')],
	dependencies: gnome_speech_deps,
	install: true,
	install_rpath: install_rpath,
)

server_conf = configuration_data()
server_conf.set('prefix', prefix)
configure_file(
	input: 'GNOME_Speech_SynthesisDriver_Festival.server.in',
	output: 'GNOME_Speech_SynthesisDriver_Festival.server',
	configuration: server_conf,
	install: true,
	install_dir: libdir / 'bonobo/servers',
)
