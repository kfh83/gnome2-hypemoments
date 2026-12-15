speech_corba = custom_target('gnome-speech-corba',
	input: '../idl/GNOME_Speech.idl',
	output: [
		'GNOME_Speech.h',
		'GNOME_Speech-common.c',
		'GNOME_Speech-skels.c',
		'GNOME_Speech-stubs.c',
		'GNOME_Speech-imodule.c',
	],
	command: [
		orbit_idl,
		'-D__GNOME_SPEECH_COMPILATION__',
		'-I', bonobo_activation_idl,
		'-I', libbonobo_idl,
		'-I', meson.project_source_root() / 'idl',
		'--add-imodule',
		'--output-dir=@OUTDIR@',
		'@INPUT@',
	],
	install: true,
	install_dir: [includedir / 'gnome-speech-1.0/gnome-speech', false, false, false, false],
)

install_headers(
	'gnome-speech.h',
	'speaker.h',
	subdir: 'gnome-speech-1.0/gnome-speech',
)

libgnomespeech = shared_library('gnomespeech',
	[
		'speaker.c',
		speech_corba[0],
		speech_corba[1],
		speech_corba[2],
		speech_corba[3],
	],
	include_directories: [top_inc],
	dependencies: gnome_speech_deps,
	version: '7.0.1',
	soversion: '7',
	install: true,
	install_rpath: install_rpath,
)

shared_module('GNOME_Speech_module',
	[speech_corba[0], speech_corba[4]],
	name_prefix: '',
	include_directories: [top_inc],
	dependencies: gnome_speech_deps,
	install: true,
	install_dir: libdir / 'orbit-2.0',
	install_rpath: install_rpath,
)

pkgconfig.generate(libgnomespeech,
	filebase: 'gnome-speech-1.0',
	name: 'gnome-speech',
	description: 'GNOME text to speech infrastructure',
	subdirs: 'gnome-speech-1.0',
	requires: ['libbonobo-2.0'],
	variables: ['idldir=${datadir}/idl/gnome-speech-1.0'],
)

gnome_speech_dep = declare_dependency(
	link_with: libgnomespeech,
	include_directories: [top_inc, include_directories('.')],
	sources: [speech_corba[0]],
	dependencies: gnome_speech_deps,
	variables: {'idldir': meson.project_source_root() / 'idl'},
)
meson.override_dependency('gnome-speech-1.0', gnome_speech_dep)
