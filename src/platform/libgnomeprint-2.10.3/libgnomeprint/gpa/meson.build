gpa_sources = files(
	'gpa-node.c',
	'gpa-list.c',
	'gpa-reference.c',
	'gpa-model.c',
	'gpa-option.c',
	'gpa-printer.c',
	'gpa-root.c',
	'gpa-config.c',
	'gpa-key.c',
	'gpa-state.c',
	'gpa-settings.c',
	'gpa-utils.c',
)

gpa_private_headers = [
	'gpa-node.h',
	'gpa-utils.h',
	'gpa-printer.h',
	'gpa-key.h',
	'gpa-state.h',
	'gpa-option.h',
	'gpa-node-private.h',
	'gpa-list.h',
	'gpa-model.h',
	'gpa-settings.h',
	'gpa-reference.h',
	'gpa-root.h',
	'gpa-config.h',
]

libgpa = static_library('gpa',
	gpa_sources,
	c_args: [
		'-DBINDIR="@0@"'.format(bindir),
		'-DDATADIR="@0@"'.format(datadir),
		'-DGPA_MODULES_DIR="@0@"'.format(gp_modules_dir),
		'-DGPA_DATA_DIR="@0@"'.format(gp_data_dir),
	],
	include_directories: [top_inc, include_directories('..')],
	dependencies: gp_deps,
)

install_headers(gpa_private_headers, install_dir: gp_private_inc_dir)
