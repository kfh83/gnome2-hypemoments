lib_inc = include_directories('.')
mapi_props = files('../docs/mapi-properties')
gen_propnames = files('gen_propnames.py')

e2k_propnames_h = custom_target('e2k-propnames.h',
	input: ['e2k-propnames.h.in', mapi_props],
	output: 'e2k-propnames.h',
	command: [python3, gen_propnames, 'h', '@INPUT0@', '@INPUT1@', '@OUTPUT@'],
)
e2k_propnames_c = custom_target('e2k-propnames.c',
	input: ['e2k-propnames.c.in', mapi_props],
	output: 'e2k-propnames.c',
	command: [python3, gen_propnames, 'c', '@INPUT0@', '@INPUT1@', '@OUTPUT@'],
)
e2k_proptags_h = custom_target('e2k-proptags.h',
	input: ['e2k-proptags.h.in', mapi_props],
	output: 'e2k-proptags.h',
	command: [python3, gen_propnames, 'tags', '@INPUT0@', '@INPUT1@', '@OUTPUT@'],
)

e2k_marshal = gnome.genmarshal('e2k-marshal',
	sources: 'e2k-marshal.list',
	prefix: 'e2k_marshal',
)

lib_gen_headers = [e2k_propnames_h, e2k_proptags_h, e2k_marshal[1]]

libexchange = shared_library('exchange',
	[
		'e2k-action.c',
		'e2k-autoconfig.c',
		'e2k-context.c',
		'e2k-encoding-utils.c',
		'e2k-freebusy.c',
		'e2k-global-catalog.c',
		'e2k-http-utils.c',
		'e2k-kerberos.c',
		'e2k-operation.c',
		'e2k-path.c',
		'e2k-properties.c',
		'e2k-restriction.c',
		'e2k-result.c',
		'e2k-rule.c',
		'e2k-rule-xml.c',
		'e2k-security-descriptor.c',
		'e2k-sid.c',
		'e2k-uri.c',
		'e2k-utils.c',
		'e2k-xml-utils.c',
		'e2k-user-dialog.c',
	],
	e2k_marshal,
	e2k_propnames_h,
	e2k_proptags_h,
	link_with: [libxntlm],
	include_directories: [top_inc, xntlm_inc, lib_inc],
	c_args: [
		'-DCONNECTOR_PREFIX="' + prefix + '"',
		'-DCONNECTOR_LOCALEDIR="' + localedir + '"',
		'-DCONNECTOR_DATADIR="' + connector_datadir + '"',
		'-DEVOLUTION_VERSION="' + evo_shell_dep.version() + '"',
	],
	dependencies: libexchange_deps,
	install: true,
	install_dir: evo_privlibdir,
	install_rpath: install_rpath,
)
