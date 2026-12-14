# Each program compiles this file with the paths it works with.
paths_source = files('paths.c')

library = static_library('scrollkeeper',
	'database.c',
	'docs.c',
	'element.c',
	'extract.c',
	'init.c',
	'install.c',
	'merge.c',
	'message.c',
	'uninstall.c',
	'update-url.c',
	dependencies: library_deps,
	include_directories: include_dirs,
)
