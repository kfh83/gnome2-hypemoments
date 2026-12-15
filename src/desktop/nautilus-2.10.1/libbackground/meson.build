background_lib = static_library('background',
	'applier.c',
	'preferences.c',
	c_args: '-DG_LOG_DOMAIN="capplet-common"',
	include_directories: root_inc,
	dependencies: [gtk_dep, dependency('gconf-2.0'), dependency('libgnomeui-2.0')],
)
