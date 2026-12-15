gpdf_marshal = gnome.genmarshal('gpdf-marshal',
	sources: 'gpdf-marshal.list',
	prefix: 'gpdf_marshal',
)

xpdf_cflags = [
	'-DDATADIR="@0@"'.format(datadir),
	'-DGNOMELOCALEDIR="@0@"'.format(localedir),
	'-DGNOMEICONDIR="@0@"'.format(datadir / 'pixmaps'),
]

xpdf_incs = [top_inc, goo_inc, fofi_inc, splash_inc, ggv_sidebar_inc]

libxpdf = static_library('xpdf',
	[
		'Annot.cc',
		'Array.cc',
		'BuiltinFont.cc',
		'BuiltinFontTables.cc',
		'Catalog.cc',
		'CharCodeToUnicode.cc',
		'CMap.cc',
		'Decrypt.cc',
		'Dict.cc',
		'Error.cc',
		'FontEncodingTables.cc',
		'Function.cc',
		'Gfx.cc',
		'GfxFont.cc',
		'GfxState.cc',
		'GlobalParams.cc',
		'JArithmeticDecoder.cc',
		'JBIG2Stream.cc',
		'JPXStream.cc',
		'Lexer.cc',
		'Link.cc',
		'NameToCharCode.cc',
		'Object.cc',
		'Outline.cc',
		'OutputDev.cc',
		'Page.cc',
		'Parser.cc',
		'PDFDoc.cc',
		'PDFDocEncoding.cc',
		'PSTokenizer.cc',
		'Stream.cc',
		'UnicodeMap.cc',
		'UnicodeTypeTable.cc',
		'XRef.cc',
	],
	include_directories: xpdf_incs,
	cpp_args: xpdf_cflags,
	dependencies: gpdf_deps,
)

libgpdf = static_library('gpdf',
	[
		'BonoboStream.cc',
		'GnomeVFSStream.cc',
		'GPOutputDev.cc',
		'PSOutputDev.cc',
		'Thumb.cc',
		'gpdf-control.cc',
		'gpdf-link-canvas-item.cc',
		'gpdf-links-canvas-layer.cc',
		'gpdf-persist-file.cc',
		'gpdf-persist-stream.cc',
		'gpdf-stock-icons.c',
		'gpdf-view.cc',
		'gpdf-bookmarks-view.cc',
		'gpdf-thumbnails-view.cc',
		'eel-gconf-extensions.c',
		'gpdf-sidebar.c',
		'gtkgesture.c',
		'page-control.c',
		'pdf-info-dict-util.cc',
		'pdf-properties-display.c',
		'gpdf-font-face.c',
		gpdf_marshal,
	],
	include_directories: xpdf_incs,
	c_args: xpdf_cflags,
	cpp_args: xpdf_cflags,
	dependencies: gpdf_deps,
)

executable('gnome-pdf-viewer',
	[
		'TextOutputDev.cc',
		'bonobo-application-x-pdf.cc',
		'nautilus-pdf-property-page.cc',
		gpdf_marshal[1],
	],
	link_with: [libgpdf, libxpdf, libsplash, libfofi, libgoo, libggv_sidebar],
	include_directories: xpdf_incs,
	c_args: xpdf_cflags,
	cpp_args: xpdf_cflags,
	dependencies: gpdf_deps,
	install: true,
	install_dir: libexecdir,
	install_rpath: install_rpath,
)

install_data(
	'fitwidth.png',
	'stock_book-closed-mark.png',
	'stock_book-closed.png',
	'stock_book-opened-mark.png',
	'stock_book-opened.png',
	'stock_bookmarks.png',
	install_dir: datadir / 'pixmaps/gpdf',
)

install_data(
	'gpdf-print-progress-dialog.glade',
	'gpdf-properties-dialog.glade',
	install_dir: datadir / 'gpdf/glade',
)

install_data('gpdf-control-ui.xml', install_dir: datadir / 'gnome-2.0/ui')

server_conf = configuration_data()
server_conf.set('LIBEXECDIR', libexecdir)
server_in = configure_file(
	input: 'GNOME_PDF.server.in.in',
	output: 'GNOME_PDF.server.in',
	configuration: server_conf,
)

custom_target(
	input: server_in,
	output: 'GNOME_PDF.server',
	command: [merge_xml, msgfmt, meson.project_source_root() / 'po', '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: libdir / 'bonobo/servers',
)
