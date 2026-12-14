browser = executable('bonobo-browser',
	'bonobo-browser.c',
	'component-details.c',
	'component-info.c',
	'component-list.c',
	'oaf-helper.c',
	'window.c',
	c_args: [
		'-DBONOBO_BROWSER_DATADIR="@0@"'.format(datadir),
		'-DBONOBO_SUPPORT_LOCALEDIR="@0@"'.format(localedir),
	],
	dependencies: bonoboui_dep,
	install: true,
	install_rpath: install_rpath,
)
install_data('bonobo-browser.xml', install_dir: uidir)
custom_target(
	input: 'bonobo-browser.desktop.in',
	output: 'bonobo-browser.desktop',
	command: [merge_command, '--desktop-style'],
	env: {'LC_ALL': 'C.UTF-8'},
	install: true,
	install_dir: datadir / 'applications',
)
