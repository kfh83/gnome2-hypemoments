src_inc = include_directories('../src')
test_args = ['-DSOURCE_DIR="@0@"'.format(meson.project_source_root() / 'src')]

test('themes', executable('test-themes', 'test-themes.c',
	c_args: test_args,
	include_directories: [root_inc, src_inc],
	dependencies: metacity_deps,
	link_with: metacity_private,
))
test('preview-icons', executable('test-preview-icons', 'test-preview-icons.c',
	include_directories: [root_inc, src_inc],
	dependencies: metacity_deps,
	link_with: metacity_private,
))

with_display = find_program('with-display', 'xvfb-run')
python = import('python').find_installation()
run_gconf = find_program('run-with-gconfd', required: false)
if not run_gconf.found()
	# The tool that starts a private gconfd belongs to the GConf source tree.
	subdir_done()
endif
gconfd = find_program('gconfd-2')
gconftool = find_program('gconftool-2')

xtst_dep = dependency('xtst', include_type: 'system')

test_wm = executable('test-wm', 'test-wm.c',
	c_args: test_args + ['-DMETACITY_PATH="@0@"'.format(metacity_program.full_path())],
	include_directories: root_inc,
	dependencies: [glib_dep, x11_deps, xtst_dep],
)
test('wm', with_display,
	args: [python, '--', run_gconf.full_path(), gconfd.full_path(), gconftool.full_path(), test_wm.full_path()],
	env: {'TEST_GCONFTOOL': gconftool.full_path(), 'LC_ALL': 'C.UTF-8'},
	depends: [gconfd, gconftool, metacity_program, test_wm],
	timeout: 120,
)
