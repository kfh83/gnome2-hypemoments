libeaddressbooksearch = static_library('eaddressbooksearch',
	[
		'e-addressbook-search-dialog.c',
	],
	shell_idl[0],
	include_directories: [
		top_inc,
		widgets_misc_inc,
		shell_inc,
	],
	c_args: [
		'-DG_LOG_DOMAIN="e-addressbook-search"',
		'-DSEARCH_RULE_DIR="' + ruledir + '"',
	],
	dependencies: common_deps,
)

install_data('addresstypes.xml', install_dir: ruledir)
