bookmarks_inc = include_directories('.')

bookmarks_all_h = [
	'ephy-bookmarks.h',
	'ephy-bookmark-action.h',
	'ephy-bookmarks-editor.h',
	'ephy-bookmarks-export.h',
	'ephy-bookmarks-import.h',
	'ephy-bookmarks-menu.h',
	'ephy-bookmarksbar-model.h',
	'ephy-bookmarksbar.h',
	'ephy-bookmark-properties.h',
	'ephy-favorites-menu.h',
	'ephy-new-bookmark.h',
	'ephy-topic-action.h',
	'ephy-topics-selector.h',
]

ephy_bookmarks_type_builtins_h = custom_target('ephy-bookmarks-type-builtins.h',
	input: bookmarks_all_h,
	output: 'ephy-bookmarks-type-builtins.h',
	command: [
		glib_mkenums,
		'--fhead', '#ifndef EPHY_BOOKMARKS_TYPE_BUILTINS_H\n#define EPHY_BOOKMARKS_TYPE_BUILTINS_H 1\n\n#include <glib-object.h>\n\nG_BEGIN_DECLS\n\n',
		'--ftail', 'G_END_DECLS\n\n#endif /* EPHY_BOOKMARKS_TYPE_BUILTINS_H */\n',
		'--fprod', '\n/* --- @basename@ --- */',
		'--eprod', '#define EPHY_TYPE_@ENUMSHORT@ @enum_name@_get_type()\nGType @enum_name@_get_type (void);\n',
		'@INPUT@',
	],
	capture: true,
	install: true,
	install_dir: headerdir,
)

ephy_bookmarks_type_builtins_c = custom_target('ephy-bookmarks-type-builtins.c',
	input: bookmarks_all_h,
	output: 'ephy-bookmarks-type-builtins.c',
	command: [
		glib_mkenums,
		'--fhead', '#include "ephy-bookmarks-type-builtins.h"\n\n',
		'--fprod', '\n/* enumerations from "@basename@" */\n#include "@basename@"',
		'--vhead', 'static const G@Type@Value _@enum_name@_values[] = {',
		'--vprod', '  { @VALUENAME@, "@VALUENAME@", "@valuenick@" },',
		'--vtail', '  { 0, NULL, NULL }\n};\n\nGType\n@enum_name@_get_type (void)\n{\n  static gsize type = 0;\n  if (g_once_init_enter (&type)) {\n    GType gtype = g_@type@_register_static ("@EnumName@", _@enum_name@_values);\n    g_once_init_leave (&type, gtype);\n  }\n  return (GType) type;\n}\n\n',
		'@INPUT@',
	],
	capture: true,
)

install_headers('ephy-bookmarks.h', install_dir: headerdir)

libephybookmarks = static_library('ephybookmarks',
	[
		'ephy-bookmarks.c',
		'ephy-bookmark-action.c',
		'ephy-bookmarks-editor.c',
		'ephy-bookmarks-export.c',
		'ephy-bookmarks-import.c',
		'ephy-bookmarks-menu.c',
		'ephy-bookmarksbar-model.c',
		'ephy-bookmarksbar.c',
		'ephy-bookmark-properties.c',
		'ephy-favorites-menu.c',
		'ephy-new-bookmark.c',
		'ephy-topic-action.c',
		'ephy-topics-selector.c',
	],
	ephy_bookmarks_type_builtins_h,
	ephy_bookmarks_type_builtins_c,
	ephy_embed_type_builtins_h,
	ephy_lib_type_builtins_h,
	ephy_marshal[1],
	egg_typebuiltins_h,
	include_directories: [top_inc, lib_inc, egg_inc, widgets_inc, embed_inc, src_inc, bookmarks_inc],
	dependencies: ephy_deps,
)
