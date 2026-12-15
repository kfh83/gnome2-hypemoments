libbackground = static_library('background',
	'applier.c',
	'preferences.c',
	c_args: [
		'-DG_LOG_DOMAIN="capplet-common"',
		'-DGNOMELOCALEDIR="@0@"'.format(localedir),
	],
	include_directories: root_inc,
	dependencies: common_deps,
)
libbackground_dep = declare_dependency(
	link_with: libbackground,
	include_directories: include_directories('.'),
	dependencies: common_deps,
)
