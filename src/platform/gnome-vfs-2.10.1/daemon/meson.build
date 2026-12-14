vfs_daemon = executable('gnome-vfs-daemon',
	'gnome-vfs-async-daemon.c',
	'gnome-vfs-daemon-dir-handle.c',
	'gnome-vfs-daemon-handle.c',
	'gnome-vfs-daemon.c',
	c_args: [path_args, '-DG_LOG_DOMAIN="libgnomevfs"'],
	include_directories: include_directories('../libgnomevfs'),
	link_with: libgnomevfsdaemon,
	dependencies: vfs_dep,
	install: true,
	install_rpath: install_rpath,
	install_dir: libexecdir,
)
configure_file(
	input: 'GNOME_VFS_Daemon.server.in',
	output: 'GNOME_VFS_Daemon.server',
	configuration: paths,
	install_dir: serverdir,
)
