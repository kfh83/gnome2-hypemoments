foreach name : [
	'Accessibility',
	'Accessories',
	'Applications',
	'Development',
	'Edutainment',
	'Games',
	'Graphics',
	'Internet',
	'Multimedia',
	'Office',
	'Other',
	'Settings-Accessibility',
	'Settings',
	'System-Settings',
	'System-Tools',
]
	i18n.merge_file(
		input: name + '.directory.in',
		output: name + '.directory',
		type: 'desktop',
		po_dir: '../po',
		install: true,
		install_dir: datadir / 'desktop-directories',
	)
endforeach
