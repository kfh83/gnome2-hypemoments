with_display = find_program('with-display', 'xvfb-run')
test_glade = files('test-libglade-gtk.glade')

test('parser', executable('test-parser', 'test-parser.c', dependencies: libglade_dep), protocol: 'tap')

test('value-parse', with_display,
	args: executable('test-value-parse', 'test-value-parse.c', dependencies: libglade_dep),
)

test('widgets', with_display,
	args: [
		executable('test-widgets', 'test-widgets.c', dependencies: libglade_dep),
		files('../examples/example.glade', '../examples/first.glade', '../examples/simple.glade'),
	],
	protocol: 'tap',
)

test('module', with_display,
	args: [
		executable('test-module', 'test-module.c', dependencies: libglade_dep),
		shared_module('testwidget', 'testwidget.c', dependencies: libglade_dep),
	],
	protocol: 'tap',
)

# The interface names a function of the program that creates a widget.
test_libglade_gtk = executable('test-libglade-gtk', 'test-libglade-gtk.c', export_dynamic: true, dependencies: libglade_dep)
test('convert', with_display,
	args: [files('test-convert'), libglade_convert, test_glade, test_libglade_gtk],
)
