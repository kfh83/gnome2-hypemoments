# Programs that make windows to try the window manager with by hand
foreach name, source : {
	'wm-tester': 'main.c',
	'test-gravity': 'test-gravity.c',
	'test-resizing': 'test-resizing.c',
	'focus-window': 'focus-window.c',
	'test-size-hints': 'test-size-hints.c',
}
	executable(name, source, include_directories: root_inc, dependencies: metacity_deps)
endforeach
