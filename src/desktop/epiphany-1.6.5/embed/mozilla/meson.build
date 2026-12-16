embed_mozilla_inc = include_directories('.')

mozilla_include_subdirs = [
	'caps', 'chardet', 'chrome', 'commandhandler', 'content', 'cookie',
	'docshell', 'dom', 'exthandler', 'find', 'helperAppDlg', 'gfx',
	'gtkembedmoz', 'history', 'js', 'layout', 'locale',
	'mimetype', 'necko', 'nkcache', 'passwordmgr', 'pipboot',
	'pipnss', 'pref', 'shistory', 'sidebar', 'string', 'uriloader',
	'uconv', 'wallet', 'webbrowserpersist', 'webbrwsr', 'widget',
	'windowwatcher', 'xmlextras', 'xpcom', 'xpconnect',
]

moz_cpp_args = [
	'-isystem', mozilla_include_root,
	'-include', mozilla_include_root / 'mozilla-config.h',
	'-DSHARE_DIR="' + pkgdatadir + '"',
	'-DMOZILLA_HOME="' + mozilla_home + '"',
	'-DMOZILLA_PREFIX="' + mozilla_prefix + '"',
	'-DALLOW_PRIVATE_API',
]
foreach d : mozilla_include_subdirs
	moz_cpp_args += ['-isystem', mozilla_include_root / d]
endforeach

libephymozillaembed = static_library('ephymozillaembed',
	[
		'ContentHandler.cpp',
		'EphyContentPolicy.cpp',
		'EphyHeaderSniffer.cpp',
		'EphyBrowser.cpp',
		'EphyHistoryListener.cpp',
		'EphySidebar.cpp',
		'EphySingle.cpp',
		'EphyUtils.cpp',
		'EventContext.cpp',
		'GlobalHistory.cpp',
		'MozDownload.cpp',
		'MozillaPrivate.cpp',
		'MozRegisterComponents.cpp',
		'PrintingPromptService.cpp',
		'mozilla-download.cpp',
		'mozilla-embed.cpp',
		'mozilla-embed-event.cpp',
		'mozilla-embed-persist.cpp',
		'mozilla-embed-single.cpp',
		'mozilla-notifiers.cpp',
		'FilePicker.cpp',
		'GtkNSSClientAuthDialogs.cpp',
		'GtkNSSDialogs.cpp',
		'GtkNSSKeyPairDialogs.cpp',
		'GtkNSSSecurityWarningDialogs.cpp',
	],
	ephy_embed_type_builtins_h,
	ephy_lib_type_builtins_h,
	ephy_marshal[1],
	include_directories: [top_inc, lib_inc, embed_inc, embed_mozilla_inc],
	cpp_args: moz_cpp_args,
	dependencies: ephy_deps + [mozilla_gtkmozembed_dep, mozilla_xpcom_dep],
)
