bvw_marshal = gnome.genmarshal('baconvideowidget-marshal',
	sources: 'baconvideowidget-marshal.list',
	prefix: 'baconvideowidget_marshal',
	internal: false,
)

plparser_marshal = gnome.genmarshal('totemplparser-marshal',
	sources: 'totemplparser-marshal.list',
	prefix: 'totemplparser_marshal',
	internal: false,
)

plparser_builtins = gnome.mkenums('totem-pl-parser-builtins',
	sources: ['totem-pl-parser.h'],
	h_template: 'totem-pl-parser-builtins.h.in',
	c_template: 'totem-pl-parser-builtins.c.in',
	install_header: true,
	install_dir: includedir / 'totem/1/plparser',
)

totem_cflags = [
	'-D_REENTRANT',
	'-DGNOMELOCALEDIR="@0@"'.format(localedir),
	'-DGCONF_PREFIX="/apps/totem"',
	'-DDATADIR="@0@"'.format(datadir),
	'-DLIBEXECDIR="@0@"'.format(libexecdir),
	'-DLOGO_PATH=DATADIR""G_DIR_SEPARATOR_S"totem"G_DIR_SEPARATOR_S"totem_logo.png"',
]

plparser_deps = [
	gtk_dep,
	libxml_dep,
	gnome_vfs_dep,
	gnome_vfs_module_dep,
	libnautilus_burn_dep,
]

install_headers(
	'totem-disc.h',
	'totem-pl-parser.h',
	subdir: 'totem/1/plparser',
)

libtotem_plparser = shared_library('totem-plparser',
	[
		'totem-disc.c',
		'totem-pl-parser.c',
		plparser_builtins,
		plparser_marshal,
	],
	include_directories: [top_inc],
	c_args: totem_cflags,
	dependencies: plparser_deps,
	version: '0.0.0',
	soversion: '0',
	install: true,
	install_rpath: install_rpath,
)

pkgconfig.generate(libtotem_plparser,
	filebase: 'totem-plparser',
	name: 'totem-plparser',
	description: 'Totem Playlist Parser library',
	subdirs: 'totem/1/plparser',
	requires: ['gtk+-2.0', 'libxml-2.0', 'gnome-vfs-2.0', 'gnome-vfs-module-2.0'],
	variables: ['gconf_serverdir=${libexecdir}'],
)

totem_plparser_dep = declare_dependency(
	link_with: libtotem_plparser,
	include_directories: include_directories('.'),
	sources: [plparser_builtins[1]],
	dependencies: plparser_deps,
)
meson.override_dependency('totem-plparser', totem_plparser_dep)

gst_deps = [
	gst_dep,
	gst_audio_dep,
	gst_video_dep,
	gst_tag_dep,
	gst_pbutils_dep,
]

x_deps = [
	x11_dep,
	xtst_dep,
	xrandr_dep,
	xxf86vm_dep,
	xrender_dep,
]

common_gnome_deps = [
	glib_dep,
	gobject_dep,
	gthread_dep,
	gtk_dep,
	gtk_x11_dep,
	libglade_dep,
	gconf_dep,
	libgnome_dep,
	libgnomeui_dep,
	gnome_vfs_dep,
	gnome_vfs_module_dep,
	gnome_desktop_dep,
	libnautilus_burn_dep,
	m_dep,
] + gst_deps + x_deps

libbaconvideowidget = static_library('baconvideowidget',
	[
		'bacon-video-widget-gst.c',
		'gstscreenshot.c',
		'bacon-resize.c',
		'video-utils.c',
		bvw_marshal,
	],
	include_directories: [top_inc],
	c_args: totem_cflags,
	dependencies: common_gnome_deps,
)

libbaconpropertiespage = static_library('baconpropertiespage',
	[
		'bacon-video-widget-properties.c',
		bvw_marshal[1],
	],
	include_directories: [top_inc],
	c_args: totem_cflags,
	dependencies: common_gnome_deps,
)

executable('totem',
	[
		'bacon-message-connection.c',
		'totem.c',
		'totem-remote.c',
		'totem-preferences.c',
		'totem-stock-icons.c',
		'totem-scrsaver.c',
		'totem-options.c',
		'totem-interface.c',
		'totem-playlist.c',
		'totem-screenshot.c',
		'totem-session.c',
		'totem-skipto.c',
		'totem-sublang.c',
		'totem-time-label.c',
		'totem-uri.c',
		'totem-statusbar.c',
		'totem-gromit.c',
		bvw_marshal[1],
		plparser_builtins[1],
	],
	link_with: [libtotem_plparser, libbaconvideowidget, libbaconpropertiespage],
	include_directories: [top_inc],
	c_args: totem_cflags,
	dependencies: common_gnome_deps,
	export_dynamic: true,
	install: true,
	install_rpath: install_rpath,
)

executable('totem-video-thumbnailer',
	[
		'totem-video-thumbnailer.c',
		bvw_marshal[1],
	],
	link_with: [libbaconvideowidget],
	include_directories: [top_inc],
	c_args: totem_cflags,
	dependencies: common_gnome_deps,
	install: true,
	install_rpath: install_rpath,
)

shared_module('totem-properties-page',
	[
		'totem-properties-main.c',
		'totem-properties-view.c',
		totem_mime_types_h,
		bvw_marshal[1],
	],
	name_prefix: 'lib',
	link_with: [libbaconvideowidget, libbaconpropertiespage],
	include_directories: [top_inc],
	c_args: totem_cflags,
	dependencies: common_gnome_deps + [libnautilus_extension_dep],
	install: true,
	install_dir: libdir / 'nautilus/extensions-1.0',
	install_rpath: install_rpath,
)
