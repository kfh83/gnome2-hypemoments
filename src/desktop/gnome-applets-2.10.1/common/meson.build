download_lib = static_library('download', 'download.c',
	include_directories: root_inc,
	dependencies: [glib_dep, vfs_dep],
)
download_dep = declare_dependency(
	link_with: download_lib,
	include_directories: include_directories('.'),
	dependencies: [glib_dep, vfs_dep],
)

json_read_lib = static_library('json-read', 'json-read.c',
	include_directories: root_inc,
	dependencies: json_dep,
)
json_read_dep = declare_dependency(
	link_with: json_read_lib,
	include_directories: include_directories('.'),
	dependencies: json_dep,
)
