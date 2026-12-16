subdir('search-bar')

executable('users-admin',
	'main.c',
	'callbacks.c',
	'user-settings.c',
	'group-settings.c',
	'passwd.c',
	'transfer.c',
	'user_group.c',
	'md5.c',
	'md5_crypt.c',
	'users-table.c',
	'groups-table.c',
	'table.c',
	'user-group-xml.c',
	'profiles-table.c',
	'profile-settings.c',
	'privileges-table.c',
	c_args: gst_c_args,
	dependencies: [libsetuptool_dep, libsearchbar_dep],
	install: true,
	install_rpath: install_rpath,
)

users_desktop_in = configure_file(
	input: 'users.desktop.in.in',
	output: 'users.desktop.in',
	configuration: desktop_conf,
)

i18n.merge_file(
	input: users_desktop_in,
	output: 'users.desktop',
	type: 'desktop',
	po_dir: po_dir,
	install: true,
	install_dir: applicationsdir,
)
