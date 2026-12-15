in_folder = find_program('in-folder', 'in_folder.py', dirs: meson.project_source_root() / '../../tools')

test('svg-pixbuf', executable('test-svg-pixbuf', 'test-svg-pixbuf.c', dependencies: compat_dep),
	env: {'G_TEST_SRCDIR': meson.current_source_dir()},
)
test('bookmarks-file', in_folder, args: executable('test-bookmarks-file', 'test-bookmarks-file.c',
	dependencies: compat_dep,
))
