# These two work on the keyrings of whoever runs them.
executable('list-keyrings', 'list-keyrings.c', dependencies: gnome_keyring_dep)
executable('test-keyring', 'test-keyring.c', dependencies: gnome_keyring_dep)

keyring_daemon = find_program('gnome-keyring-daemon', required: false)
if not keyring_daemon.found()
	subdir_done()
endif

python = import('python').find_installation()
foreach name : ['items', 'keyrings', 'network', 'operations', 'prompts', 'values']
	test(name, python,
		args: [
			files('run-with-private-home.py'),
			executable('test-' + name, 'test-' + name + '.c', 'daemon.c', dependencies: [gnome_keyring_dep, gio_dep, dependency('gmodule-2.0')]),
		],
		env: {'GNOME_KEYRING_DAEMON': keyring_daemon.full_path(), 'LC_ALL': 'C.UTF-8'},
		protocol: 'tap',
	)
endforeach
