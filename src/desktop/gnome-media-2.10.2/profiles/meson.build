gmp_cflags = [
	'-DG_LOG_DOMAIN="gnome-media-profiles"',
	'-DGMP_GLADE_DIR="@0@"'.format(datadir / 'gnome-media/glade'),
	'-DGM_AUDIO_GLADE_FILE="gnome-audio-profiles.glade2"',
	'-DGNOMELOCALEDIR="@0@"'.format(localedir),
]

gmp_deps = [
	gconf_dep,
	gtk_dep,
	libglade_dep,
	libgnome_dep,
	libgnomeui_dep,
]

gmp_headers = [
	'audio-profile.h',
	'audio-profile-choose.h',
	'audio-profile-edit.h',
	'audio-profiles-edit.h',
	'gnome-media-profiles.h',
]

install_headers(gmp_headers, subdir: 'gnome-media/profiles')

libgnome_media_profiles = shared_library('gnome-media-profiles',
	[
		'audio-profile.c',
		'audio-profiles-edit.c',
		'audio-profile-edit.c',
		'audio-profile-choose.c',
		'gnome-media-profiles.c',
		'gmp-util.c',
	],
	include_directories: [top_inc],
	c_args: gmp_cflags,
	dependencies: gmp_deps,
	version: '0.0.0',
	soversion: '0',
	install: true,
	install_rpath: install_rpath,
)

libgnome_media_profiles_dep = declare_dependency(
	link_with: libgnome_media_profiles,
	include_directories: [top_inc],
	dependencies: gmp_deps,
)

meson.override_dependency('gnome-media-profiles', libgnome_media_profiles_dep)

pkgconfig.generate(libgnome_media_profiles,
	name: 'GNOME Media Profiles',
	description: 'Media Profiles describing audio codec settings for output',
	filebase: 'gnome-media-profiles',
	subdirs: 'gnome-media',
	requires: ['gconf-2.0', 'gtk+-2.0', 'libglade-2.0', 'libgnome-2.0'],
)

executable('gnome-audio-profiles-properties',
	'gnome-audio-profiles-properties.c',
	include_directories: [top_inc],
	c_args: gmp_cflags,
	dependencies: [libgnome_media_profiles_dep],
	install: true,
	install_rpath: install_rpath,
)

shared_module('gnome-media-profiles-glade',
	'glade/gnome-media-profiles-glade.c',
	name_prefix: 'lib',
	include_directories: [top_inc],
	c_args: gmp_cflags,
	dependencies: [libgnome_media_profiles_dep],
	install: true,
	install_dir: libdir / 'libglade/2.0',
	install_rpath: install_rpath,
)

install_data('gnome-audio-profiles.glade2', install_dir: datadir / 'gnome-media/glade')

configure_file(
	input: 'gnome-audio-profiles.schemas.in.in',
	output: 'gnome-audio-profiles.schemas',
	copy: true,
	install: true,
	install_dir: sysconfdir / 'gconf/schemas',
)

meson.add_install_script(
	install_schemas,
	gconftool.full_path(),
	sysconfdir,
	sysconfdir / 'gconf/schemas/gnome-audio-profiles.schemas',
	skip_if_destdir: true,
)
