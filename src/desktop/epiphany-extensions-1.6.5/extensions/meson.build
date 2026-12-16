ext_defs = [
	{
		'dir': 'actions',
		'lib': 'libactionsextension',
		'xml': 'actions',
		'c_sources': [
			'ephy-actions-extension-editor-dialog.c',
			'ephy-actions-extension-properties-dialog.c',
			'ephy-actions-extension-util.c',
			'ephy-actions-extension.c',
			'extension.c',
		],
		'glade': ['action-properties.glade', 'actions-editor.glade'],
	},
	{
		'dir': 'adblock',
		'lib': 'libadblockextension',
		'xml': 'adblock',
		'c_sources': [
			'ephy-adblock-extension.c',
			'ad-blocker.c',
			'ad-uri-tester.c',
			'extension.c',
		],
		'moz_sources': [
			'mozilla/MozAdBlocker.cpp',
			'mozilla/mozilla-helpers.cpp',
		],
		'data': ['adblock-patterns', 'adblock-statusbar-icon.svg'],
	},
	{
		'dir': 'bookmarks-tray',
		'lib': 'libbookmarkstrayextension',
		'xml': 'bookmarks-tray',
		'c_sources': [
			'ephy-bookmarks-tray-extension.c',
			'extension.c',
		],
		'ui_xml': ['ephy-bookmarks-tray-ui.xml'],
	},
	{
		'dir': 'certificates',
		'lib': 'libcertificatesextension',
		'xml': 'certificates',
		'c_sources': [
			'ephy-certificates-extension.c',
			'extension.c',
		],
	},
	{
		'dir': 'error-viewer',
		'lib': 'liberrorviewerextension',
		'xml': 'error-viewer',
		'c_sources': [
			'ephy-error-viewer-extension.c',
			'error-viewer.c',
			'link-checker.c',
			'extension.c',
		],
		'moz_sources': [
			'mozilla/ErrorViewerConsoleListener.cpp',
			'mozilla/ErrorViewerURICheckerObserver.cpp',
			'mozilla/register-listener.cpp',
			'mozilla/mozilla-helpers.cpp',
			'mozilla/mozilla-link-checker.cpp',
		],
		'glade': ['error-viewer.glade'],
	},
	{
		'dir': 'extensions-manager-ui',
		'lib': 'libextensionsmanageruiextension',
		'xml': 'extensions-manager-ui',
		'c_sources': [
			'ephy-extensions-manager-ui-extension.c',
			'extensions-manager-ui.c',
			'extension.c',
		],
		'glade': ['extensions-manager-ui.glade'],
	},
	{
		'dir': 'gestures',
		'lib': 'libgesturesextension',
		'xml': 'gestures',
		'c_sources': [
			'ephy-gesture.c',
			'ephy-gestures-extension.c',
			'gestures.c',
			'stroke.c',
		],
		'data': ['ephy-gestures.xml'],
	},
	{
		'dir': 'page-info',
		'lib': 'libpageinfoextension',
		'xml': 'page-info',
		'c_sources': [
			'ephy-page-info-extension.c',
			'page-info-dialog.c',
			'extension.c',
		],
		'moz_sources': [
			'mozilla/mozilla-helpers.cpp',
			'mozilla/PageInfoPrivate.cpp',
		],
		'glade': ['page-info.glade'],
		'ui_xml': ['page-info-context-ui.xml'],
	},
	{
		'dir': 'select-stylesheet',
		'lib': 'libselectstylesheetextension',
		'xml': 'select-stylesheet',
		'c_sources': [
			'ephy-css-menu.c',
			'ephy-select-stylesheet-extension.c',
			'extension.c',
		],
		'moz_sources': [
			'mozilla/mozilla-helpers.cpp',
		],
	},
	{
		'dir': 'sidebar',
		'lib': 'libsidebarextension',
		'xml': 'sidebar',
		'c_sources': [
			'ephy-sidebar-extension.c',
			'ephy-sidebar.c',
			'ephy-sidebar-embed.c',
			'sidebar-commands.c',
			'extension.c',
		],
		'ui_xml': ['epiphany-sidebar-ui.xml'],
	},
	{
		'dir': 'smart-bookmarks',
		'lib': 'libsmartbookmarksextension',
		'xml': 'smart-bookmarks',
		'c_sources': [
			'smart-bookmarks-extension.c',
			'smart-bookmarks.c',
		],
		'moz_sources': [
			'mozilla/mozilla-selection.cpp',
		],
	},
	{
		'dir': 'tab-groups',
		'lib': 'libtabgroupsextension',
		'xml': 'tab-groups',
		'c_sources': [
			'ephy-tab-grouper.c',
			'ephy-tab-groups-extension.c',
			'tab-groups.c',
		],
	},
	{
		'dir': 'tab-states',
		'lib': 'libtabstatesextension',
		'xml': 'tab-states',
		'c_sources': [
			'ephy-tab-states-extension.c',
			'extension.c',
		],
	},
	{
		'dir': 'tabsmenu',
		'lib': 'libtabsmenuextension',
		'xml': 'tabsmenu',
		'c_sources': [
			'ephy-tab-move-menu.c',
			'ephy-tabs-menu-extension.c',
			'tabs-menu.c',
		],
	},
]

foreach ext : ext_defs
	d = ext['dir']
	libname = ext['lib']
	xmlbase = ext['xml']
	incs = [top_inc, include_directories(d)]
	srcs = []
	foreach s : ext['c_sources']
		srcs += d / s
	endforeach

	link_libs = []
	deps = ext_deps
	if ext.has_key('moz_sources')
		incs += include_directories(d / 'mozilla')
		moz_srcs = []
		foreach ms : ext['moz_sources']
			moz_srcs += d / ms
		endforeach
		moz_lib = static_library(libname + '_moz',
			moz_srcs,
			include_directories: incs,
			dependencies: ext_deps + moz_deps,
			cpp_args: moz_cpp_args,
		)
		link_libs += moz_lib
		deps += moz_deps
	endif

	shared_module(libname,
		srcs,
		name_prefix: '',
		include_directories: incs,
		link_with: link_libs,
		dependencies: deps,
		c_args: common_c_args,
		install: true,
		install_dir: extensionsdir,
		install_rpath: install_rpath,
	)

	xml_in = custom_target(xmlbase + '.xml.in',
		input: d / (xmlbase + '.xml.in.in'),
		output: xmlbase + '.xml.in',
		command: [
			python3, '-c',
			'import pathlib, sys; s = pathlib.Path(sys.argv[1]).read_text(); s = s.replace("%GETTEXT_PACKAGE%", sys.argv[3]).replace("%LOCALE_DIR%", sys.argv[4]).replace("%LIBRARY%", sys.argv[5]).replace("%EXTENSION_DIR%", sys.argv[6]); pathlib.Path(sys.argv[2]).write_text(s)',
			'@INPUT@', '@OUTPUT@', gettext_package, localedir, libname + '.so', extensionsdir,
		],
	)

	custom_target(xmlbase + '.xml',
		input: xml_in,
		output: xmlbase + '.xml',
		command: [merge_xml, msgfmt, po_dir, '@INPUT@', '@OUTPUT@'],
		install: true,
		install_dir: extensionsdir,
	)

	if ext.has_key('glade')
		glade_files = []
		foreach f : ext['glade']
			glade_files += d / f
		endforeach
		install_data(glade_files, install_dir: pkgdatadir / 'glade')
	endif

	if ext.has_key('ui_xml')
		ui_files = []
		foreach f : ext['ui_xml']
			ui_files += d / f
		endforeach
		install_data(ui_files, install_dir: pkgdatadir / 'xml')
	endif

	if ext.has_key('data')
		data_files = []
		foreach f : ext['data']
			data_files += d / f
		endforeach
		install_data(data_files, install_dir: pkgdatadir)
	endif
endforeach
