subdir('gpaui')

gpui_headers = [
	'gnome-print-preview.h',
	'gnome-font-dialog.h',
	'gnome-print-dialog.h',
	'gnome-print-unit-selector.h',
	'gnome-print-paper-selector.h',
	'gnome-print-config-dialog.h',
	'gnome-print-job-preview.h',
]

gpui_marshal = gnome.genmarshal('gnome-printui-marshal',
	sources: 'gnome-printui-marshal.list',
	prefix: 'libgnomeprintui_marshal',
)

gpui_enums = gnome.mkenums('libgnomeprintui-enum-types',
	sources: files(gpui_headers),
	h_template: 'libgnomeprintui-enum-types.h.template',
	c_template: 'libgnomeprintui-enum-types.c.template',
	install_header: true,
	install_dir: gpui_inc_dir,
)

libgnomeprintui = library('gnomeprintui-2-2',
	'gnome-print-i18n.c',
	'gnome-print-preview.c',
	'gnome-canvas-hacktext.c',
	'gnome-print-job-preview.c',
	'gnome-printer-selector.c',
	'gnome-print-copies.c',
	'gnome-print-dialog.c',
	'gnome-print-config-dialog.c',
	'gnome-print-widget.c',
	'gnome-font-dialog.c',
	'gnome-print-paper-preview.c',
	'gnome-print-unit-selector.c',
	'gnome-print-paper-selector.c',
	gpui_marshal,
	gpui_enums,
	version: '0.1.0',
	soversion: '0',
	c_args: [
		'-DG_LOG_DOMAIN="libgnomeprintui"',
		'-DWE_ARE_LIBGNOMEPRINT_INTERNALS',
		'-DGNOMELOCALEDIR="@0@"'.format(localedir),
		'-DGNOME_PRINT_LIBDIR="@0@"'.format(libdir / 'gnome-print'),
		'-DBINDIR="@0@"'.format(bindir),
		'-DDATADIR="@0@"'.format(datadir),
	],
	include_directories: [top_inc],
	link_whole: [libgpaui],
	dependencies: gpui_deps,
	install: true,
	install_rpath: install_rpath,
)

install_headers(gpui_headers, install_dir: gpui_inc_dir)

gpui_public_dir = meson.current_build_dir() / 'public'
run_command(
	python3, '-c',
	'import os, sys\n'
	+ 'pub, src, gen = sys.argv[1:4]\n'
	+ 'os.makedirs(pub, exist_ok=True)\n'
	+ 'def link(src_path):\n'
	+ '    p = os.path.join(pub, os.path.basename(src_path))\n'
	+ '    if os.path.lexists(p): os.unlink(p)\n'
	+ '    os.symlink(src_path, p)\n'
	+ 'link(gen)\n'
	+ 'for h in sys.argv[4:]:\n'
	+ '    link(os.path.join(src, h))\n',
	gpui_public_dir / 'libgnomeprintui',
	meson.current_source_dir(),
	meson.current_build_dir() / 'libgnomeprintui-enum-types.h',
	gpui_headers,
	check: true,
)

configure_file(
	input: 'libgnomeprintui-2.2.pc.in',
	output: 'libgnomeprintui-2.2.pc',
	configuration: {
		'prefix': prefix,
		'exec_prefix': prefix,
		'libdir': libdir,
		'includedir': includedir,
		'VERSION': meson.project_version(),
	},
	install_dir: pkgconfigdir,
)

libgnomeprintui_dep = declare_dependency(
	sources: [gpui_enums[1]],
	compile_args: ['-I' + gpui_public_dir],
	link_with: libgnomeprintui,
	dependencies: [gtk_dep, libgnomeprint_dep, libgnomecanvas_dep],
	version: meson.project_version(),
)
meson.override_dependency('libgnomeprintui-2.2', libgnomeprintui_dep)
