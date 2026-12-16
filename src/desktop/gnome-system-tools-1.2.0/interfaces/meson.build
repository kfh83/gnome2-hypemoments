interfaces = [
	'boot.glade',
	'common.glade',
	'disks.glade',
	'network.glade',
	'services.glade',
	'shares.glade',
	'time.glade',
	'users.glade',
]

fix_pl = files('fix.pl')

foreach iface : interfaces
	custom_target(iface,
		input: iface + '.in',
		output: iface,
		command: [perl_prog, fix_pl, pixmapsdir],
		feed: true,
		capture: true,
		install: true,
		install_dir: interfacesdir,
	)
endforeach
