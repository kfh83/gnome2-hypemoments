egg_inc = include_directories('.')

egg_marshal = gnome.genmarshal('eggmarshalers',
	sources: 'eggmarshalers.list',
	prefix: '_egg_marshal',
)

egg_headers = [
	'eggtreemultidnd.h',
	'egg-editable-toolbar.h',
	'egg-toolbars-model.h',
	'egg-toolbar-editor.h',
	'eggstatusicon.h',
	'eggtrayicon.h',
	'eggtraymanager.h',
]

egg_typebuiltins_h = custom_target('eggtypebuiltins.h',
	input: egg_headers,
	output: 'eggtypebuiltins.h',
	command: [
		glib_mkenums,
		'--fhead', '#ifndef __EGGTYPEBUILTINS_H__\n#define __EGGTYPEBUILTINS_H__ 1\n\n#include <glib-object.h>\n\nG_BEGIN_DECLS\n\n',
		'--ftail', 'G_END_DECLS\n\n#endif /* __EGGTYPEBUILTINS_H__ */\n',
		'--fprod', '\n/* --- @basename@ --- */',
		'--eprod', '#define EGG_TYPE_@ENUMSHORT@ @enum_name@_get_type()\nGType @enum_name@_get_type (void);\n',
		'@INPUT@',
	],
	capture: true,
)

egg_typebuiltins_c = custom_target('eggtypebuiltins.c',
	input: egg_headers,
	output: 'eggtypebuiltins.c',
	command: [
		glib_mkenums,
		'--fhead', '#include "eggtypebuiltins.h"\n\n',
		'--fprod', '\n/* enumerations from "@basename@" */\n#include "@basename@"',
		'--vhead', 'static const G@Type@Value _@enum_name@_values[] = {',
		'--vprod', '  { @VALUENAME@, "@VALUENAME@", "@valuenick@" },',
		'--vtail', '  { 0, NULL, NULL }\n};\n\nGType\n@enum_name@_get_type (void)\n{\n  static gsize type = 0;\n  if (g_once_init_enter (&type)) {\n    GType gtype = g_@type@_register_static ("@EnumName@", _@enum_name@_values);\n    g_once_init_leave (&type, gtype);\n  }\n  return (GType) type;\n}\n\n',
		'@INPUT@',
	],
	capture: true,
)

libegg = static_library('egg',
	[
		'eggtreemultidnd.c',
		'egg-editable-toolbar.c',
		'egg-toolbars-model.c',
		'egg-toolbar-editor.c',
		'eggstatusicon.c',
		'eggtrayicon.c',
		'eggtraymanager.c',
	],
	egg_marshal,
	egg_typebuiltins_h,
	egg_typebuiltins_c,
	include_directories: [top_inc, egg_inc],
	c_args: ['-DCURSOR_DIR="' + (pkgdatadir / 'art') + '"'],
	dependencies: ephy_deps,
)
