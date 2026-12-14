moniker_std = shared_module('moniker_gnome_vfs_std',
	'bonobo-moniker-extender-file.c',
	'bonobo-moniker-file.c',
	'bonobo-moniker-vfs.c',
	'bonobo-storage-fs.c',
	'bonobo-storage-vfs.c',
	'bonobo-stream-fs.c',
	'bonobo-stream-vfs.c',
	'gnome-moniker-std.c',
	c_args: '-DG_LOG_DOMAIN="GnomeVFSMonikers"',
	dependencies: vfs_dep,
	install: true,
	install_rpath: install_rpath,
	install_dir: monikerdir,
)

server = configure_file(input: 'GNOME_VFS_Moniker_std.server.in', output: 'GNOME_VFS_Moniker_std.server.in', configuration: paths)
custom_target(
	input: server,
	output: 'GNOME_VFS_Moniker_std.server',
	command: [merge_command, '--ba-style'],
	env: {'LC_ALL': 'C.UTF-8'},
	install: true,
	install_dir: serverdir,
)
