custom_target('default-prefs.js',
	input: ['default-prefs-common.js', 'default-prefs-mozilla.js'],
	output: 'default-prefs.js',
	command: [python3, '-c', 'import pathlib, sys; pathlib.Path(sys.argv[3]).write_text(pathlib.Path(sys.argv[1]).read_text() + pathlib.Path(sys.argv[2]).read_text())', '@INPUT0@', '@INPUT1@', '@OUTPUT@'],
	install: true,
	install_dir: pkgdatadir,
)

custom_target('GNOME_Epiphany_Automation.server',
	input: 'GNOME_Epiphany_Automation.server.in',
	output: 'GNOME_Epiphany_Automation.server',
	command: [intltool_merge, '-o', '-u', '-q', po_dir, '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: serverdir,
)

foreach d : ['epiphany', 'bme']
	i18n.merge_file(
		input: d + '.desktop.in',
		output: d + '.desktop',
		type: 'desktop',
		po_dir: po_dir,
		install: true,
		install_dir: desktopdir,
	)
endforeach

foreach s : ['epiphany', 'epiphany-lockdown']
	custom_target(s + '.schemas',
		input: s + '.schemas.in',
		output: s + '.schemas',
		command: [merge_xml, msgfmt, po_dir, '@INPUT@', '@OUTPUT@'],
		install: true,
		install_dir: schemadir,
	)
	meson.add_install_script(
		install_schemas,
		gconftool.full_path(),
		sysconfdir,
		schemadir / (s + '.schemas'),
		skip_if_destdir: true,
	)
endforeach

install_data('epiphany.applications', install_dir: datadir / 'application-registry')
install_data(
	'epiphany-extension.xsd',
	'epiphany.xhtml',
	'mime-types-permissions.xml',
	'epiphany-bookmarks-html.xsl',
	install_dir: pkgdatadir,
)

install_data(
	'art/epiphany-close-tab.png',
	'art/epiphany-entry.png',
	'art/epiphany-download.png',
	'art/epiphany-history.png',
	'art/epiphany-popup-hidden.png',
	'art/epiphany-bookmarks.png',
	'art/hand-open.png',
	install_dir: pkgdatadir / 'art',
)
install_data('art/epiphany-bookmarks.png', install_dir: datadir / 'pixmaps')

install_data(
	'glade/certificate-dialogs.glade',
	'glade/epiphany.glade',
	'glade/prefs-dialog.glade',
	'glade/print.glade',
	install_dir: pkgdatadir / 'glade',
)

install_data(
	'ui/epiphany-bookmarksbar.xml',
	'ui/epiphany-fs-toolbar.xml',
	'ui/epiphany-bookmark-editor-ui.xml',
	'ui/epiphany-ui.xml',
	'ui/epiphany-toolbar.xml',
	'ui/epiphany-history-window-ui.xml',
	install_dir: pkgdatadir,
)
