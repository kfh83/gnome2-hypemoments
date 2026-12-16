embed_inc = include_directories('.')

embed_inst_h = [
	'ephy-command-manager.h',
	'ephy-cookie-manager.h',
	'ephy-embed.h',
	'ephy-embed-event.h',
	'ephy-embed-factory.h',
	'ephy-embed-persist.h',
	'ephy-embed-prefs.h',
	'ephy-embed-single.h',
	'ephy-embed-shell.h',
	'ephy-history.h',
	'ephy-password-manager.h',
	'ephy-permission-manager.h',
]

ephy_embed_type_builtins_h = custom_target('ephy-embed-type-builtins.h',
	input: embed_inst_h,
	output: 'ephy-embed-type-builtins.h',
	command: [
		glib_mkenums,
		'--fhead', '#ifndef EPHY_EMBED_TYPE_BUILTINS_H\n#define EPHY_EMBED_TYPE_BUILTINS_H 1\n\n#include <glib-object.h>\n\nG_BEGIN_DECLS\n\n',
		'--ftail', 'G_END_DECLS\n\n#endif /* EPHY_EMBED_TYPE_BUILTINS_H */\n',
		'--fprod', '\n/* --- @basename@ --- */',
		'--eprod', '#define EPHY_TYPE_@ENUMSHORT@ @enum_name@_get_type()\nGType @enum_name@_get_type (void);\n',
		'@INPUT@',
	],
	capture: true,
	install: true,
	install_dir: headerdir,
)

ephy_embed_type_builtins_c = custom_target('ephy-embed-type-builtins.c',
	input: embed_inst_h,
	output: 'ephy-embed-type-builtins.c',
	command: [
		glib_mkenums,
		'--fhead', '#include "ephy-embed-type-builtins.h"\n\n',
		'--fprod', '\n/* enumerations from "@basename@" */\n#include "@basename@"',
		'--vhead', 'static const G@Type@Value _@enum_name@_values[] = {',
		'--vprod', '  { @VALUENAME@, "@VALUENAME@", "@valuenick@" },',
		'--vtail', '  { 0, NULL, NULL }\n};\n\nGType\n@enum_name@_get_type (void)\n{\n  static gsize type = 0;\n  if (g_once_init_enter (&type)) {\n    GType gtype = g_@type@_register_static ("@EnumName@", _@enum_name@_values);\n    g_once_init_leave (&type, gtype);\n  }\n  return (GType) type;\n}\n\n',
		'@INPUT@',
	],
	capture: true,
)

install_headers(embed_inst_h, install_dir: headerdir)

subdir('mozilla')

libephyembed = static_library('ephyembed',
	[
		'downloader-view.c',
		'ephy-command-manager.c',
		'ephy-cookie-manager.c',
		'ephy-download.c',
		'ephy-embed.c',
		'ephy-embed-dialog.c',
		'ephy-embed-event.c',
		'ephy-embed-persist.c',
		'ephy-embed-single.c',
		'ephy-embed-shell.c',
		'ephy-encodings.c',
		'ephy-favicon-cache.c',
		'ephy-history.c',
		'ephy-password-manager.c',
		'ephy-permission-manager.c',
		'find-dialog.c',
		'print-dialog.c',
	],
	ephy_embed_type_builtins_h,
	ephy_embed_type_builtins_c,
	ephy_lib_type_builtins_h,
	ephy_marshal[1],
	include_directories: [top_inc, lib_inc, egg_inc, widgets_inc, embed_inc, embed_mozilla_inc],
	c_args: [
		'-DSHARE_DIR="' + pkgdatadir + '"',
		'-isystem', mozilla_include_root / 'gtkembedmoz',
	],
	dependencies: ephy_deps + [mozilla_gtkmozembed_dep],
)

libephyembedfactory = static_library('ephyembedfactory',
	['ephy-embed-factory.c'],
	ephy_embed_type_builtins_h,
	ephy_lib_type_builtins_h,
	include_directories: [top_inc, lib_inc, embed_inc, embed_mozilla_inc],
	c_args: ['-isystem', mozilla_include_root / 'gtkembedmoz'],
	dependencies: ephy_deps + [mozilla_gtkmozembed_dep],
)
