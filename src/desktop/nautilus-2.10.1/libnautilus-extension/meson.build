extension_headers = files(
	'nautilus-column.h',
	'nautilus-column-provider.h',
	'nautilus-extension-types.h',
	'nautilus-file-info.h',
	'nautilus-menu-item.h',
	'nautilus-menu-provider.h',
	'nautilus-property-page.h',
	'nautilus-property-page-provider.h',
	'nautilus-info-provider.h',
)
install_headers(extension_headers, install_dir: includedir / 'nautilus/libnautilus-extension')

extension_public_deps = [glib_dep, gtk_dep, vfs_dep]
libextension = shared_library('nautilus-extension',
	'nautilus-column.c',
	'nautilus-column-provider.c',
	'nautilus-extension-types.c',
	'nautilus-file-info.c',
	'nautilus-menu-item.c',
	'nautilus-menu-provider.c',
	'nautilus-property-page.c',
	'nautilus-property-page-provider.c',
	'nautilus-info-provider.c',
	c_args: '-DDATADIR="@0@"'.format(datadir),
	include_directories: root_inc,
	dependencies: extension_public_deps,
	version: '1.0.0',
	install: true,
	install_rpath: install_rpath,
)
extension_dep = declare_dependency(
	include_directories: root_inc,
	link_with: libextension,
	dependencies: extension_public_deps,
)
meson.override_dependency('libnautilus-extension', extension_dep)

configure_file(
	input: 'libnautilus-extension.pc.in',
	output: 'libnautilus-extension.pc',
	configuration: {
		'prefix': prefix,
		'exec_prefix': prefix,
		'libdir': libdir,
		'includedir': includedir,
		'VERSION': meson.project_version(),
	},
	install_dir: libdir / 'pkgconfig',
)
