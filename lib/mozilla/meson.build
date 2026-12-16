project('mozilla', 'c', 'cpp',
	version: '1.7.13',
	meson_version: '>= 1.3.0',
	default_options: [
		'c_std=gnu17',
		'warning_level=2',
		'werror=true',
	],
)

python3 = find_program('python3')
nspr_dep = dependency('nspr')
gtk_dep = dependency('gtk+-2.0')
glib_dep = dependency('glib-2.0')
with_display = find_program('with-display')
in_folder = find_program('in-folder')

prefix = get_option('prefix')
libdir = prefix / get_option('libdir')
includedir = prefix / get_option('includedir')
moz_ver = meson.project_version()

repo_root = meson.project_source_root() / '../..'
obj_dir = meson.current_build_dir() / 'obj'
dist_bin = obj_dir / 'dist/bin'
dist_include = obj_dir / 'dist/include'

mozilla_stamp = custom_target('mozilla-1.7.13',
	output: 'mozilla-stamp.h',
	input: ['build_mozilla.py'],
	command: [
		python3,
		files('build_mozilla.py'),
		repo_root,
		obj_dir,
		prefix,
		libdir,
		'@OUTPUT@',
	],
	console: true,
	build_by_default: true,
)

meson.add_install_script(
	python3,
	files('install_mozilla.py'),
	obj_dir,
	libdir / ('mozilla-' + moz_ver),
	prefix,
)

install_data('mozilla.desktop',
	install_dir: get_option('datadir') / 'applications',
)

mozilla_xpcom_dep = declare_dependency(
	sources: [mozilla_stamp],
	dependencies: [nspr_dep],
	compile_args: [
		'-I' + dist_include,
		'-I' + (dist_include / 'xpcom'),
		'-I' + (dist_include / 'string'),
	],
	link_args: [
		'-L' + dist_bin,
		'-Wl,-rpath-link,' + dist_bin,
		'-lxpcom',
	],
	variables: {
		'prefix': prefix,
		'libdir': libdir / ('mozilla-' + moz_ver),
		'includedir': includedir / ('mozilla-' + moz_ver),
		'build_includedir': dist_include,
		'build_libdir': dist_bin,
	},
)

mozilla_gtkmozembed_dep = declare_dependency(
	sources: [mozilla_stamp],
	dependencies: [mozilla_xpcom_dep, gtk_dep],
	compile_args: [
		'-I' + (dist_include / 'gtkembedmoz'),
	],
	link_args: [
		'-L' + dist_bin,
		'-Wl,-rpath-link,' + dist_bin,
		'-lgtkembedmoz',
	],
	variables: {
		'prefix': prefix,
		'libdir': libdir / ('mozilla-' + moz_ver),
		'includedir': includedir / ('mozilla-' + moz_ver),
		'build_includedir': dist_include,
		'build_libdir': dist_bin,
	},
)

meson.override_dependency('mozilla-xpcom', mozilla_xpcom_dep)
meson.override_dependency('mozilla-gtkmozembed', mozilla_gtkmozembed_dep)

test_embed = executable('test-gtkmozembed',
	'tests/test-gtkmozembed.c',
	dependencies: [mozilla_gtkmozembed_dep, glib_dep, gtk_dep],
	build_rpath: dist_bin,
)

test('gtkmozembed', with_display,
	args: [in_folder, test_embed],
	env: {
		'MOZILLA_FIVE_HOME': dist_bin,
		'LD_LIBRARY_PATH': dist_bin,
	},
	suite: 'mozilla',
	timeout: 30,
)

test_xptcall = executable('test-xptcall',
	'tests/test-xptcall.cpp',
	dependencies: [mozilla_xpcom_dep],
	build_rpath: dist_bin,
)

test('xptcall', test_xptcall,
	env: {
		'LD_LIBRARY_PATH': dist_bin,
	},
	suite: 'mozilla',
	timeout: 15,
)
