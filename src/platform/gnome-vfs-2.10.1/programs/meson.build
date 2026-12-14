vfs_programs = []
foreach name : ['cat', 'copy', 'info', 'ls', 'mkdir', 'mv', 'rm']
	vfs_programs += executable('gnomevfs-' + name,
		'gnomevfs-' + name + '.c',
		dependencies: [vfs_dep, popt_dep],
		install: true,
		install_rpath: install_rpath,
	)
endforeach
