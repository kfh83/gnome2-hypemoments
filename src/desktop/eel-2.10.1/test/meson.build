# Programs to try the library's widgets by hand
foreach name, shared : {
	'test-eel-background': false,
	'test-eel-editable-label': false,
	'test-eel-ellipsizing': false,
	'test-eel-gtk-style': true,
	'test-eel-image-scrolled': true,
	'test-eel-image-table': true,
	'test-eel-labeled-image': true,
	'test-eel-pixbuf-scale': true,
	'test-eel-pixbuf-tile': true,
}
	executable(name, name + '.c', shared ? 'test.c' : [],
		c_args: '-DDATADIR="@0@"'.format(datadir),
		include_directories: root_inc,
		dependencies: eel_dep,
	)
endforeach
