manual_dir = datadir / 'gnome/help/user-guide/C'

install_data(
	'user-guide.xml',
	'legal.xml',
	'glossary.xml',
	'gosbasic.xml',
	'goscustaccess.xml',
	'goscustdesk.xml',
	'goscustdesk-remotedesktop.xml',
	'goscustlookandfeel.xml',
	'gosdeskback.xml',
	'goseditmainmenu.xml',
	'gosmetacity.xml',
	'gosnautilus.xml',
	'gosoverview.xml',
	'gospanel.xml',
	'gosstartsession.xml',
	'part1.xml',
	'part2.xml',
	'plaingnomestartpreftools.xml',
	install_dir: manual_dir,
)

wgos_files = [
	'wgosbasic.xml',
	'wgoscustaccess.xml',
	'wgoscustdesk.xml',
	'wgoscustlookandfeel.xml',
	'wgosdeskback.xml',
	'wgoseditmainmenu.xml',
	'wgosmetacity.xml',
	'wgosnautilus.xml',
	'wgosoverview.xml',
	'wgospanel.xml',
	'wgosstartsession.xml',
]

foreach wgos : wgos_files
	install_symlink(wgos,
		pointing_to: 'user-guide.xml',
		install_dir: manual_dir,
	)
endforeach

install_subdir('figures', install_dir: manual_dir)

omf_files += custom_target('user-guide-C.omf',
	input: 'user-guide-C.omf',
	output: 'user-guide-C.omf',
	command: [preinstall, manual_dir / 'user-guide.xml', '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: datadir / 'omf/user-guide',
)
