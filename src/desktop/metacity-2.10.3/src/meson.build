paths_args = [
	'-DG_LOG_DOMAIN="metacity"',
	'-DSN_API_NOT_YET_FROZEN=1',
	'-DMETACITY_DATADIR="@0@"'.format(datadir),
	'-DMETACITY_LIBDIR="@0@"'.format(libdir),
	'-DMETACITY_LIBEXECDIR="@0@"'.format(libexecdir),
	'-DMETACITY_LOCALEDIR="@0@"'.format(localedir),
	'-DMETACITY_PKGDATADIR="@0@"'.format(pkgdatadir),
]
images = gnome.compile_resources('metacity-resources', 'metacity.gresource.xml', c_name: 'metacity')

# The theme code, which the window manager and the theme viewer share
theme_sources = files('gradient.c', 'theme.c', 'theme-parser.c', 'util.c')

metacity_private = library('metacity-private',
	theme_sources, 'preview-widget.c', images,
	c_args: paths_args,
	include_directories: root_inc,
	dependencies: metacity_deps,
	version: '0.0.0',
	install: true,
	install_rpath: install_rpath,
)
metacity_private_headers = ['common.h', 'gradient.h', 'preview-widget.h', 'theme.h', 'theme-parser.h', 'util.h']
install_headers(metacity_private_headers,
	subdir: 'metacity-1/metacity-private',
)
run_command(
	find_program('python3'), '-c',
	'import os, sys; dst = sys.argv[1]; src = sys.argv[2]; os.makedirs(dst, exist_ok=True)\n'
	+ 'for h in sys.argv[3:]:\n'
	+ '    p = os.path.join(dst, h)\n'
	+ '    if os.path.lexists(p): os.unlink(p)\n'
	+ '    os.symlink(os.path.join(src, h), p)\n',
	meson.current_build_dir() / 'public/metacity-private',
	meson.current_source_dir(),
	metacity_private_headers,
	check: true,
)
meson.override_dependency('libmetacity-private', declare_dependency(
	compile_args: ['-I' + (meson.current_build_dir() / 'public')],
	link_with: metacity_private,
	dependencies: gtk_dep,
	version: meson.project_version(),
))
configure_file(
	input: 'libmetacity-private.pc.in',
	output: 'libmetacity-private.pc',
	configuration: {
		'prefix': prefix,
		'exec_prefix': prefix,
		'libdir': libdir,
		'includedir': includedir,
		'libexecdir': libexecdir,
		'VERSION': meson.project_version(),
	},
	install_dir: libdir / 'pkgconfig',
)

metacity_program = executable('metacity',
	theme_sources, images,
	'async-getprop.c',
	'bell.c',
	'compositor.c',
	'constraints.c',
	'core.c',
	'delete.c',
	'display.c',
	'draw-workspace.c',
	'effects.c',
	'eggaccelerators.c',
	'errors.c',
	'eventqueue.c',
	'fixedtip.c',
	'frame.c',
	'frames.c',
	'group.c',
	'group-props.c',
	'iconcache.c',
	'keybindings.c',
	'main.c',
	'menu.c',
	'metaaccellabel.c',
	'place.c',
	'prefs.c',
	'resizepopup.c',
	'screen.c',
	'session.c',
	'stack.c',
	'tabpopup.c',
	'themewidget.c',
	'ui.c',
	'window.c',
	'window-props.c',
	'workspace.c',
	'xprops.c',
	c_args: paths_args,
	include_directories: root_inc,
	dependencies: metacity_deps,
	install: true,
	install_rpath: install_rpath,
)
executable('metacity-theme-viewer', 'theme-viewer.c',
	c_args: paths_args,
	include_directories: root_inc,
	dependencies: metacity_deps,
	link_with: metacity_private,
	install: true,
	install_rpath: install_rpath,
)
executable('metacity-dialog', 'metacity-dialog.c',
	c_args: paths_args,
	include_directories: root_inc,
	dependencies: [glib_dep, gtk_dep, x11_deps],
	install: true,
	install_dir: libexecdir,
	install_rpath: install_rpath,
)

custom_target(
	input: 'metacity.desktop.in',
	output: 'metacity.desktop',
	command: [merge_command, '--desktop-style'],
	env: merge_env,
	install: true,
	install_dir: datadir / 'gnome/wm-properties',
)
schemas = [custom_target(
	input: 'metacity.schemas.in',
	output: 'metacity.schemas',
	command: [merge_command, '--schemas-style'],
	env: merge_env,
	install: true,
	install_dir: schemadir,
)]

# Tools for working on Metacity, which aren't installed
executable('testgradient', 'gradient.c', 'testgradient.c', 'util.c',
	c_args: paths_args, include_directories: root_inc, dependencies: metacity_deps)
executable('testasyncgetprop', 'async-getprop.c', 'testasyncgetprop.c',
	include_directories: root_inc, dependencies: metacity_deps)

subdir('tools')
subdir('wm-tester')
subdir('themes')
