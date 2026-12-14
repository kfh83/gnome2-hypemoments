# These open a window and wait for the user.
foreach name, source : {
	'druid': 'testdruid.c',
	'entry': 'testentry.c',
	'gnome': 'testgnome.c',
	'iconlist': 'testiconlist.c',
	'password-dialog': 'test-password-dialog.c',
}
	executable('test-' + name, source,
		c_args: [log_domain, dir_args, '-DGNOMEUISRCDIR="@0@"'.format(meson.current_source_dir())],
		dependencies: gnomeui_dep,
	)
endforeach
