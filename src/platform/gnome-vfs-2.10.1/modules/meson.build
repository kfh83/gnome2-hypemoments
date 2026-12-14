module_sources = {
	'bzip2': files('bzip2-method.c'),
	'computer': files('computer-method.c'),
	'dns-sd': files('dns-sd-method.c'),
	'file': files('file-method.c', 'fstype.c'),
	'ftp': files('ftp-method.c'),
	'gzip': files('gzip-method.c'),
	'http': files('http-neon-method.c', 'http-proxy.c'),
	'network': files('network-method.c'),
	'nntp': files('nntp-method.c'),
	'sftp': files('pty-open.c', 'sftp-method.c'),
	'tar': files('tar-method.c'),
	'vfs-pipe': files('pipe-method.c'),
	'vfs-test': files('test-method.c'),
	'vfs-translate': files('translate-method.c'),
}
module_deps = {
	'bzip2': bzip2_dep,
	'ftp': gssapi_dep,
	'gzip': zlib_dep,
	'http': neon_dep,
	'vfs-test': libxml_dep,
}
module_confs = files('default-modules.conf')

if cdda_dep[0].found() and cdda_dep[1].found()
	module_sources += {'cdda': files('cdda-cddb.c', 'cdda-method.c')}
	module_deps += {'cdda': cdda_dep}
	module_confs += files('cdda-module.conf')
endif
if smbclient_dep.found()
	module_sources += {'smb': files('smb-method.c')}
	module_deps += {'smb': smbclient_dep}
	module_confs += files('smb-module.conf')
endif
if openssl_dep.found()
	module_confs += files('ssl-modules.conf')
endif

module_args = [
	path_args,
	'-DG_LOG_DOMAIN="gnome-vfs-modules"',
	'-DSSH_PROGRAM="@0@"'.format(ssh.found() ? ssh.full_path() : 'ssh'),
]
modules = []
foreach name, sources : module_sources
	modules += shared_module(name, sources,
		c_args: module_args,
		dependencies: [vfs_dep, module_deps.get(name, [])],
		install: true,
		install_rpath: install_rpath,
		install_dir: modulesdir,
	)
endforeach
install_data(module_confs, install_dir: modulesconfdir)
