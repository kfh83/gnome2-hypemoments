editor_idl = custom_target('Editor-idl',
	input: 'Editor.idl',
	output: ['Editor.h', 'Editor-common.c', 'Editor-skels.c', 'Editor-stubs.c'],
	command: [orbit_idl, '--output-dir', '@OUTDIR@', idl_args, '@INPUT@'],
)

spell_idl = custom_target('Spell-idl',
	input: 'Spell.idl',
	output: ['Spell.h', 'Spell-common.c', 'Spell-skels.c', 'Spell-stubs.c'],
	command: [orbit_idl, '--output-dir', '@OUTDIR@', idl_args, '@INPUT@'],
)

editor_c_args = [
	'-DG_LOG_DOMAIN="gtkhtml"',
	'-DSRCDIR="@0@"'.format(meson.current_source_dir()),
	'-DPREFIX="@0@"'.format(prefix),
	'-DICONDIR="@0@"'.format(gtkhtml_icondir),
	'-DGTKHTML_DATADIR="@0@"'.format(gtkhtml_datadir),
	'-DGNOMELOCALEDIR="@0@"'.format(localedir),
	'-DGLADE_DATADIR="@0@"'.format(gtkhtml_datadir),
	'-DSYSCONFDIR="@0@"'.format(sysconfdir),
	'-DDATADIR="@0@"'.format(datadir),
	'-DLIBDIR="@0@"'.format(libdir),
]

editor_sources = [
	'body.c',
	'cell.c',
	'control-data.c',
	'dialog.c',
	'editor-control-factory.c',
	'engine.c',
	'html-stream-mem.c',
	'image.c',
	'link.c',
	'menubar.c',
	'paragraph.c',
	'persist-file.c',
	'persist-stream.c',
	'popup.c',
	'properties.c',
	'replace.c',
	'rule.c',
	'search.c',
	'spellchecker.c',
	'table.c',
	'template.c',
	'text.c',
	'toolbar.c',
	'utils.c',
	'gi-colors.c',
	'gi-color-palette.c',
	'gi-color-group.c',
	'gi-combo-box.c',
	'gi-color-combo.c',
]

# Compile generated ORBit IDL C files separately without strict prototype warnings
editor_idl_lib = static_library('gnome-gtkhtml-editor-idl',
	editor_idl,
	spell_idl,
	include_directories: [src_inc, include_directories('.')],
	dependencies: editor_deps,
	c_args: ['-Wno-missing-prototypes', '-Wno-missing-declarations', '-Wno-unused-variable', '-Wno-deprecated-declarations'],
)

libgnome_gtkhtml_editor = static_library('gnome-gtkhtml-editor',
	editor_sources,
	editor_idl[0],
	spell_idl[0],
	htmlmarshal_h,
	include_directories: [src_inc, include_directories('.')],
	dependencies: editor_deps,
	c_args: editor_c_args,
)

editor_shlib = shared_module('gnome-gtkhtml-editor-' + editor_api_version,
	'editor-control-shlib.c',
	editor_idl[0],
	spell_idl[0],
	htmlmarshal_h,
	include_directories: [src_inc, include_directories('.')],
	link_whole: [libgnome_gtkhtml_editor, editor_idl_lib],
	link_with: libgtkhtml,
	dependencies: editor_deps,
	c_args: editor_c_args,
	install: true,
	install_dir: privlibdir,
	install_rpath: install_rpath,
)

executable('test_editor',
	'e-html-utils.c',
	'htmlsourceview.c',
	'test-html-editor-control.c',
	editor_idl[0],
	spell_idl[0],
	htmlmarshal_h,
	include_directories: [src_inc, include_directories('.')],
	link_with: [libgnome_gtkhtml_editor, editor_idl_lib, libgtkhtml],
	dependencies: editor_deps,
	c_args: editor_c_args,
)

test_port = executable('test-gtkhtml-port',
	'test-gtkhtml-port.c',
	'e-html-utils.c',
	htmlmarshal_h,
	include_directories: [src_inc, include_directories('.')],
	link_with: [libgtkhtml],
	dependencies: editor_deps + [cc.find_library('dl', required: false)],
	c_args: editor_c_args,
)

test('test-port',
	with_display,
	args: [
		in_folder,
		test_port,
		editor_shlib.full_path(),
		meson.current_source_dir() / 'gtkhtml-editor-properties.glade',
	],
	depends: [editor_shlib],
	env: {
		'LC_ALL': 'C.UTF-8',
		'GNOME_ACCESSIBILITY': '0',
		'DBUS_SYSTEM_BUS_ADDRESS': 'unix:path=/nonexistent',
	},
)

server_in = configure_file(
	input: 'GNOME_GtkHTML_Editor.server.in.in',
	output: 'GNOME_GtkHTML_Editor.server.in',
	configuration: {
		'GNOME_GTKHTML_EDITOR_LOCATION': privlibdir / ('libgnome-gtkhtml-editor-' + editor_api_version + '.so'),
		'EDITOR_API_VERSION': editor_api_version,
		'GNOME_GTKHTML_EDITOR_TYPE': 'shlib',
	},
)

custom_target('GNOME_GtkHTML_Editor.server',
	input: server_in,
	output: 'GNOME_GtkHTML_Editor-' + editor_api_version + '.server',
	command: [merge_xml, msgfmt, meson.project_source_root() / 'po', '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: libdir / 'bonobo/servers',
)

foreach ui_name : ['GNOME_GtkHTML_Editor.xml', 'GNOME_GtkHTML_Editor-emacs.xml']
	configure_file(
		input: ui_name + '.in',
		output: ui_name,
		configuration: {
			'ICONSDIR': gtkhtml_icondir,
		},
		install: true,
		install_dir: gtkhtml_datadir,
	)
endforeach

install_data(
	'gtkhtml-editor-properties.glade',
	'Editor.idl',
	install_dir: gtkhtml_datadir,
)
