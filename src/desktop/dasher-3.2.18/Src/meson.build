dasher_defs = [
	'-DLOCALEDIR="@0@"'.format(localedir),
	'-DPACKAGE_LOCALE_DIR="@0@"'.format(localedir),
	'-DPROGDATA="@0@"'.format(pkgdatadir),
]

common_inc = include_directories('Common')
core_inc = include_directories('DasherCore')
gtk2_inc = include_directories('Gtk2')

libdasheralphabet = static_library('dasheralphabet',
	[
		'DasherCore/Alphabet/Alphabet.cpp',
		'DasherCore/Alphabet/AlphIO.cpp',
		'DasherCore/Alphabet/AlphabetMap.cpp',
	],
	include_directories: [top_inc, common_inc, core_inc],
	cpp_args: dasher_defs,
	dependencies: [glib_dep, expat_dep],
)

libdasherlm = static_library('dasherlm',
	[
		'DasherCore/LanguageModelling/DictLanguageModel.cpp',
		'DasherCore/LanguageModelling/LanguageModel.cpp',
		'DasherCore/LanguageModelling/PPMLanguageModel.cpp',
		'DasherCore/LanguageModelling/WordLanguageModel.cpp',
	],
	include_directories: [top_inc, common_inc, core_inc],
	cpp_args: dasher_defs,
	dependencies: [glib_dep],
)

libdashercore = static_library('dashercore',
	[
		'DasherCore/ColourIO.cpp',
		'DasherCore/CustomColours.cpp',
		'DasherCore/DasherInterface.cpp',
		'DasherCore/DasherModel.cpp',
		'DasherCore/DasherNode.cpp',
		'DasherCore/DasherSettingsInterface.cpp',
		'DasherCore/DasherView.cpp',
		'DasherCore/DasherViewSquare.cpp',
		'DasherCore/libdasher.cc',
		'DasherCore/SettingsStore.cpp',
	],
	include_directories: [top_inc, common_inc, core_inc],
	cpp_args: dasher_defs,
	dependencies: [glib_dep, expat_dep, m_dep],
)

libdashergtk = static_library('dashergtk',
	[
		'Gtk2/accessibility.cc',
		'Gtk2/canvas.cc',
		'Gtk2/dasher.cc',
		'Gtk2/edit.cc',
		'Gtk2/fileops.cc',
		'Gtk2/speech.cc',
		'Gtk2/settings_store.cc',
	],
	include_directories: [top_inc, common_inc, core_inc, gtk2_inc],
	cpp_args: dasher_defs,
	dependencies: dasher_deps,
)

executable('dasher',
	['main.cc'],
	link_with: [libdashergtk, libdashercore, libdasherlm, libdasheralphabet],
	include_directories: [top_inc, common_inc, core_inc, gtk2_inc],
	cpp_args: dasher_defs,
	dependencies: dasher_deps,
	export_dynamic: true,
	install: true,
	install_rpath: install_rpath,
)

install_data('Gtk2/dasher.glade', install_dir: pkgdatadir)
