executable('evolution-addressbook-export',
	[
		'evolution-addressbook-export.c',
		'evolution-addressbook-export-list-cards.c',
		'evolution-addressbook-export-list-folders.c',
	],
	include_directories: [top_inc, include_directories('..')],
	c_args: [
		'-DG_LOG_DOMAIN="evolution-addressbook-tools"',
		'-DEVOLUTION_LOCALEDIR="' + localedir + '"',
		'-DPREFIX="' + prefix + '"',
		'-DSYSCONFDIR="' + sysconfdir + '"',
		'-DDATADIR="' + datadir + '"',
		'-DLIBDIR="' + libdir + '"',
	],
	dependencies: common_deps,
	install: true,
	install_dir: privlibexecdir,
	install_rpath: install_rpath,
)

install_data('csv2vcard',
	install_dir: privlibexecdir,
	install_mode: 'rwxr-xr-x',
)

ab_clean_conf = configuration_data()
ab_clean_conf.set('EVOLUTION_TOOLSDIR', privlibexecdir)
configure_file(
	input: 'evolution-addressbook-clean.in',
	output: 'evolution-addressbook-clean',
	configuration: ab_clean_conf,
	install: true,
	install_dir: privlibexecdir,
	install_mode: 'rwxr-xr-x',
)
