lib_inc = include_directories('.')

subdir('egg')
subdir('widgets')

ephy_marshal = gnome.genmarshal('ephy-marshal',
	sources: 'ephy-marshal.list',
	prefix: 'ephy_marshal',
)

lib_types_h = ['ephy-node.h', 'ephy-state.h']

ephy_lib_type_builtins_h = custom_target('ephy-lib-type-builtins.h',
	input: lib_types_h,
	output: 'ephy-lib-type-builtins.h',
	command: [
		glib_mkenums,
		'--fhead', '#ifndef EPHY_LIB_TYPE_BUILTINS_H\n#define EPHY_LIB_TYPE_BUILTINS_H 1\n\n#include <glib-object.h>\n\nG_BEGIN_DECLS\n\n',
		'--ftail', 'G_END_DECLS\n\n#endif /* EPHY_LIB_TYPE_BUILTINS_H */\n',
		'--fprod', '\n/* --- @basename@ --- */',
		'--eprod', '#define EPHY_TYPE_@ENUMSHORT@ @enum_name@_get_type()\nGType @enum_name@_get_type (void);\n',
		'@INPUT@',
	],
	capture: true,
	install: true,
	install_dir: headerdir,
)

ephy_lib_type_builtins_c = custom_target('ephy-lib-type-builtins.c',
	input: lib_types_h,
	output: 'ephy-lib-type-builtins.c',
	command: [
		glib_mkenums,
		'--fhead', '#include "ephy-lib-type-builtins.h"\n\n',
		'--fprod', '\n/* enumerations from "@basename@" */\n#include "@basename@"',
		'--vhead', 'static const G@Type@Value _@enum_name@_values[] = {',
		'--vprod', '  { @VALUENAME@, "@VALUENAME@", "@valuenick@" },',
		'--vtail', '  { 0, NULL, NULL }\n};\n\nGType\n@enum_name@_get_type (void)\n{\n  static gsize type = 0;\n  if (g_once_init_enter (&type)) {\n    GType gtype = g_@type@_register_static ("@EnumName@", _@enum_name@_values);\n    g_once_init_leave (&type, gtype);\n  }\n  return (GType) type;\n}\n\n',
		'@INPUT@',
	],
	capture: true,
)

lib_inst_h = [
	'ephy-dialog.h',
	'ephy-loader.h',
	'ephy-node.h',
	'ephy-node-db.h',
	'ephy-state.h',
]

install_headers(lib_inst_h, install_dir: headerdir)

libephymisc = static_library('ephymisc',
	[
		'eel-gconf-extensions.c',
		'ephy-debug.c',
		'ephy-dialog.c',
		'ephy-dnd.c',
		'ephy-file-chooser.c',
		'ephy-file-helpers.c',
		'ephy-glade.c',
		'ephy-gui.c',
		'ephy-langs.c',
		'ephy-loader.c',
		'ephy-module.c',
		'ephy-node.c',
		'ephy-node-filter.c',
		'ephy-node-db.c',
		'ephy-object-helpers.c',
		'ephy-shlib-loader.c',
		'ephy-signal-accumulator.c',
		'ephy-state.c',
		'ephy-string.c',
		'ephy-stock-icons.c',
		'ephy-zoom.c',
	],
	ephy_marshal,
	ephy_lib_type_builtins_h,
	ephy_lib_type_builtins_c,
	include_directories: [top_inc, lib_inc, egg_inc, widgets_inc],
	c_args: ['-DSHARE_DIR="' + pkgdatadir + '"'],
	dependencies: ephy_deps,
)
