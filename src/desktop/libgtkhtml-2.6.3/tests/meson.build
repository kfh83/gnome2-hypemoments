test_helpers = static_library('test-helpers', 'helpers/test-document.c', dependencies: gtkhtml_dep)
test_helpers_dep = declare_dependency(link_with: test_helpers, dependencies: gtkhtml_dep)

# The library reads GTK's settings, which need a display.
foreach name : ['attribute-selector', 'caret', 'character-data', 'css-parser', 'css-properties', 'image-box', 'image-stream', 'link-selected',
		'node-iterator', 'restyle', 'select-element', 'selection', 'style-compare', 'xhtml']
	test(name, with_display,
		args: executable('test-' + name, 'test-' + name + '.c', dependencies: [test_helpers_dep, dependency('atk')]),
		suite: 'libgtkhtml',
	)
endforeach

# Programs for trying the widget by hand
demo_args = ['-DG_LOG_DOMAIN="GtkHtmlTest"', '-DGTKHTML_SAMPLES_DIRECTORY="@0@"'.format(meson.current_source_dir() / 'samples')]
executable('simple', 'simple.c', c_args: demo_args, dependencies: gtkhtml_dep)
executable('dom-test', 'dom-test-node-menu.c', 'dom-test-tree-model.c', 'dom-test-window.c', 'dom-test.c',
	c_args: demo_args,
	dependencies: gtkhtml_dep,
)
executable('testgtkhtml', 'debug.c', 'browser-window.c', 'prop-editor.c', 'main.c',
	c_args: demo_args,
	dependencies: [gtkhtml_dep, dependency('gnome-vfs-2.0', version: '>= 1.9.8')],
)
