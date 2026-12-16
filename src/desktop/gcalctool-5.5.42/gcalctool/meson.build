gcalc_inc = include_directories('.')

ce_parser_tab = custom_target(
	'ce_parser.tab',
	input: 'ce_parser.y',
	output: ['ce_parser.tab.c', 'ce_parser.tab.h'],
	command: [bison, '-Wnone', '-d', '-p', 'ce', '-o', '@OUTPUT0@', '@INPUT@'],
)

lr_parser_tab = custom_target(
	'lr_parser.tab',
	input: 'lr_parser.y',
	output: ['lr_parser.tab.c', 'lr_parser.tab.h'],
	command: [bison, '-Wnone', '-d', '-p', 'lr', '-o', '@OUTPUT0@', '@INPUT@'],
)

lex_ce = custom_target(
	'lex.ce.c',
	input: 'ce_tokeniser.l',
	output: 'lex.ce.c',
	command: [flex, '-8', '-i', '-Pce', '-o', '@OUTPUT@', '@INPUT@'],
)

lex_lr = custom_target(
	'lex.lr.c',
	input: 'lr_tokeniser.l',
	output: 'lex.lr.c',
	command: [flex, '-8', '-i', '-Plr', '-o', '@OUTPUT@', '@INPUT@'],
)

gcalc_c_args = [
	'-DPACKAGE_DATA_DIR="@0@"'.format(datadir),
	'-DPACKAGE_LOCALE_DIR="@0@"'.format(localedir),
	'-DPACKAGE_PIXMAP_DIR="@0@"'.format(datadir / 'pixmaps'),
]

flex_bison_c_args = gcalc_c_args + cc.get_supported_arguments(
	'-Wno-sign-compare',
	'-Wno-unused-function',
	'-Wno-unneeded-internal-declaration',
)

libparser_gen = static_library(
	'parser-gen',
	[ce_parser_tab, lr_parser_tab, lex_ce, lex_lr],
	include_directories: [root_inc, gcalc_inc],
	c_args: flex_bison_c_args,
	dependencies: gcalc_deps,
)

libgcalc_math = static_library(
	'gcalc-math',
	'ce_parser.c',
	'lr_parser.c',
	'dsfuns.c',
	'mp.c',
	'mpmath.c',
	'parser.c',
	'syntax_translation.c',
	ce_parser_tab[1],
	lr_parser_tab[1],
	include_directories: [root_inc, gcalc_inc],
	c_args: gcalc_c_args,
	link_with: libparser_gen,
	dependencies: gcalc_deps,
)

executable(
	'gcalctool',
	'calctool.c',
	'display.c',
	'functions.c',
	'get.c',
	'graphics.c',
	'gtk.c',
	ce_parser_tab[1],
	lr_parser_tab[1],
	include_directories: [root_inc, gcalc_inc],
	c_args: gcalc_c_args,
	link_with: [libgcalc_math, libparser_gen],
	dependencies: gcalc_deps,
	install: true,
	install_rpath: install_rpath,
)

install_symlink(
	'gnome-calculator',
	pointing_to: 'gcalctool',
	install_dir: get_option('bindir'),
)

install_man('gcalctool.1')
