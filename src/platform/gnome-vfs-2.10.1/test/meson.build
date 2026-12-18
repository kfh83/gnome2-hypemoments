test_programs = {}
foreach name : [
	'address',
	'async',
	'async-cancel',
	'async-directory',
	'callback',
	'channel',
	'directory',
	'directory-visit',
	'dirop',
	'disconnect',
	'dns-sd',
	'drives',
	'escape',
	'file-monitor',
	'find-directory',
	'info',
	'mime',
	'mime-handlers',
	'mime-handlers-set',
	'mime-info-cache',
	'module-selftest',
	'monitor',
	'performance',
	'process',
	'queue',
	'seek',
	'shell',
	'socket-buffer',
	'ssl',
	'symlinks',
	'sync',
	'sync-create',
	'sync-write',
	'types',
	'unlink',
	'uri',
	'volumes',
	'xfer',
]
	test_programs += {name: executable('test-' + name,
		'test-' + name + '.c',
		c_args: '-DMODULES_PATH="@0@"'.format(modulesdir),
		dependencies: [vfs_dep, popt_dep, libxml_dep],
	)}
endforeach

# The installed folder is fixed when the library is built, so the test compiles the code in with a folder of its own.
test_programs += {'configuration': executable('test-configuration',
	'test-configuration.c',
	'../libgnomevfs/gnome-vfs-configuration.c',
	c_args: ['-DSYSCONFDIR="installed"', '-DG_LOG_DOMAIN="libgnomevfs"'],
	include_directories: include_directories('../libgnomevfs'),
	dependencies: vfs_dep,
)}

test_fs_type = executable('test-filesystem-type',
	'test-filesystem-type.c',
	'../libgnomevfs/gnome-vfs-filesystem-type.c',
	include_directories: include_directories('../libgnomevfs'),
	dependencies: vfs_dep,
)
test('filesystem-type', test_fs_type)

test('mime-threads', executable('test-mime-threads', 'test-mime-threads.c', dependencies: vfs_dep))

# These come from the components below, and they are missing when an installed copy of those is used.
run_bonobo = find_program('bonobo-run-test', required: false)
run_gconf = find_program('run-with-gconfd', required: false)
if not run_bonobo.found() or not run_gconf.found()
	subdir_done()
endif
gconfd = find_program('gconfd-2')
gconftool = find_program('gconftool-2')
activation_server = find_program('bonobo-activation-server')

vfs_env = environment({
	'GNOME_VFS_MODULE_PATH': meson.project_build_root() / 'modules',
	'GNOME_VFS_MODULE_CONFIG_PATH': meson.project_source_root() / 'modules',
	'GNOME_VFS_TEST_CONFIG_FILE': meson.current_source_dir() / 'queue-test-config.xml',
	'VFS_PROGRAMS': meson.project_build_root() / 'programs',
})

foreach name, arguments : {
	'async': [files('test.input')],
	'async-cancel': [],
	'configuration': [],
	'escape': [],
	'process': [],
	'queue': [],
	'seek': [files('test.input', 'test.input')],
	'address': [],
	'disconnect': [],
	'file-monitor': [],
	'socket-buffer': [],
	'types': [],
	'uri': [],
}
	test(name, run_bonobo,
		args: [test_programs[name], '--', arguments],
		env: vfs_env,
		depends: modules,
		timeout: 120,
	)
endforeach

foreach name : ['archives', 'file', 'http', 'mime', 'nntp']
	test(name + '-module', run_gconf,
		args: [gconfd, gconftool, python, files('check_' + name + '.py')],
		env: vfs_env,
		depends: [modules, vfs_programs],
		timeout: 120,
	)
endforeach

# The test makes its certificates with the openssl program.
openssl = find_program('openssl', required: false)
if openssl_dep.found() and openssl.found()
	test('https-module', run_gconf,
		args: [gconfd, gconftool, python, files('check_https.py')],
		env: vfs_env,
		depends: [modules, vfs_programs],
		timeout: 120,
	)
endif

# The tests start the daemon from the build folder.
configure_file(
	input: '../daemon/GNOME_VFS_Daemon.server.in',
	output: 'GNOME_VFS_Daemon.server',
	configuration: paths + {'LIBEXECDIR': meson.project_build_root() / 'daemon'},
)
daemon_env = {
	'BONOBO_ACTIVATION_SERVER': activation_server.full_path(),
	'BONOBO_ACTIVATION_PATH': meson.current_build_dir(),
	'GNOME_VFS_MODULE_PATH': meson.project_build_root() / 'modules',
	'GNOME_VFS_MODULE_CONFIG_PATH': meson.current_source_dir() / 'daemon-modules',
	'VFS_PROGRAMS': meson.project_build_root() / 'programs',
}
test('daemon', run_bonobo,
	args: [python, '--', files('check_daemon.py')],
	env: daemon_env,
	depends: [modules, vfs_daemon, vfs_programs, test_programs['shell'], activation_server],
	timeout: 120,
)

# These tests mount file systems and make network interfaces, which private namespaces allow without root.
unshare = find_program('unshare', required: false)
dbus_daemon = find_program('dbus-daemon', required: false)
private_args = ['--user', '--map-root-user', '--mount', '--net']
has_private = unshare.found() and dbus_daemon.found() and \
	run_command(unshare, private_args, 'true', check: false).returncode() == 0
if udisks2_dep.found() and has_private
	fake_udisks2 = executable('fake-udisks2', 'fake-udisks2.c', dependencies: udisks2_dep)
	test('drives', unshare,
		args: [private_args, python, files('support/with_system_bus.py'),
			run_bonobo, python, '--', files('check_drives.py')],
		env: daemon_env + {
			'FAKE_UDISKS2': fake_udisks2.full_path(),
			'TEST_DRIVES': test_programs['drives'].full_path(),
		},
		depends: [modules, vfs_daemon, fake_udisks2, test_programs['drives'], activation_server],
		timeout: 240,
	)
endif

avahi_daemon = find_program('avahi-daemon', dirs: '/usr/sbin', required: false)
if avahi_dep[0].found() and avahi_dep[1].found() and has_private and avahi_daemon.found()
	test('dns-sd', unshare,
		args: [private_args, python, files('support/with_system_bus.py'),
			run_gconf, gconfd, gconftool, python, files('check_dns_sd.py')],
		env: {
			'AVAHI_DAEMON': avahi_daemon.full_path(),
			'GNOME_VFS_MODULE_PATH': meson.project_build_root() / 'modules',
			'GNOME_VFS_MODULE_CONFIG_PATH': meson.project_source_root() / 'modules',
			'TEST_DNS_SD': test_programs['dns-sd'].full_path(),
			'VFS_PROGRAMS': meson.project_build_root() / 'programs',
		},
		depends: [modules, vfs_programs, test_programs['dns-sd']],
		timeout: 120,
	)
endif

# The module names the ssh program when it is built, so the test has its own copy.
fs = import('fs')
if fs.exists('/usr/lib/openssh/sftp-server')
	sftp_module = shared_module('sftp', module_sources['sftp'],
		c_args: [path_args, '-DG_LOG_DOMAIN="gnome-vfs-modules"', '-DSSH_PROGRAM="@0@"'.format(meson.current_source_dir() / 'fake-ssh/ssh')],
		dependencies: vfs_dep,
	)
	test('sftp-module', run_gconf,
		args: [gconfd, gconftool, python, files('check_sftp.py')],
		env: {
			'GNOME_VFS_MODULE_PATH': [meson.current_build_dir(), meson.project_build_root() / 'modules'],
			'GNOME_VFS_MODULE_CONFIG_PATH': meson.project_source_root() / 'modules',
			'VFS_PROGRAMS': meson.project_build_root() / 'programs',
		},
		depends: [modules, vfs_programs, sftp_module],
		timeout: 120,
	)
endif
