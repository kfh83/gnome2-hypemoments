subdir('gpa')
subdir('ttsubset')

nox_headers = [
	'gnome-print-transport.h',
	'gnome-print-config.h',
	'gnome-print.h',
	'gp-gc.h',
	'gnome-print-job.h',
	'gnome-print-pango.h',
	'gnome-glyphlist.h',
	'gnome-pgl.h',
	'gnome-print-paper.h',
	'gnome-print-unit.h',
	'gnome-print-meta.h',
]

font_headers = [
	'gnome-font.h',
	'gnome-font-face.h',
	'gnome-rfont.h',
]

nox_private_headers = [
	'gnome-glyphlist-private.h',
	'gnome-print-private.h',
	'gnome-print-config-private.h',
	'gp-gc-private.h',
]

font_private_headers = [
	'gnome-font-private.h',
	'gnome-fontmap.h',
]

gp_enums = gnome.mkenums('libgnomeprint-enum-types',
	sources: files(nox_headers),
	h_template: 'libgnomeprint-enum-types.h.template',
	c_template: 'libgnomeprint-enum-types.c.template',
	install_header: true,
	install_dir: gp_inc_dir,
)

libgnomeprint = library('gnomeprint-2-2',
	'gnome-print.c',
	'gnome-print-stdapi.c',
	'gnome-print-config.c',
	'gnome-print-meta.c',
	'gnome-print-job.c',
	'gnome-print-multipage.c',
	'gnome-print-ps2.c',
	'gnome-print-pdf.c',
	'gnome-print-pdf-t1.c',
	'gnome-print-pdf-tt.c',
	'gnome-print-pango.c',
	'gnome-print-rbuf.c',
	'gnome-print-frgba.c',
	'gnome-print-rgbp.c',
	'gnome-print-transport.c',
	'gnome-print-i18n.c',
	'gp-path.c',
	'gp-gc.c',
	'gnome-glyphlist.c',
	'gnome-pgl.c',
	'gnome-print-encode.c',
	'gnome-print-unit.c',
	'gnome-print-paper.c',
	'gnome-fontmap.c',
	'gnome-font.c',
	'gnome-font-face.c',
	'gnome-rfont.c',
	'gnome-font-family.c',
	'art_rgba_rgba_affine.c',
	'art_rgba_svp.c',
	gp_enums,
	version: '0.1.0',
	soversion: '0',
	c_args: [
		'-DG_LOG_DOMAIN="GnomePrint"',
		'-DGNOMELOCALEDIR="@0@"'.format(localedir),
		'-DBINDIR="@0@"'.format(bindir),
		'-DDATADIR="@0@"'.format(datadir),
		'-DGNOME_PRINT_MODULES_DIR="@0@"'.format(gp_modules_dir),
	],
	include_directories: [top_inc],
	link_whole: [libgpa, libttsubset],
	dependencies: gp_deps,
	install: true,
	install_rpath: install_rpath,
)

install_headers(nox_headers + font_headers, install_dir: gp_inc_dir)
install_headers(nox_private_headers + font_private_headers, install_dir: gp_private_inc_dir)

# Stage public and private headers in the build tree so subprojects (such as libgnomeprintui)
# can include <libgnomeprint/...> and <libgnomeprint/private/...> without a prior install.
gp_public_dir = meson.current_build_dir() / 'public'
run_command(
	python3, '-c',
	'import os, sys\n'
	+ 'pub, priv, src, gpa, gen = sys.argv[1:6]\n'
	+ 'os.makedirs(pub, exist_ok=True)\n'
	+ 'os.makedirs(priv, exist_ok=True)\n'
	+ 'def link(dst_dir, src_path):\n'
	+ '    p = os.path.join(dst_dir, os.path.basename(src_path))\n'
	+ '    if os.path.lexists(p): os.unlink(p)\n'
	+ '    os.symlink(src_path, p)\n'
	+ 'link(pub, gen)\n'
	+ 'mode = None\n'
	+ 'for a in sys.argv[6:]:\n'
	+ '    if a in ("--pub", "--priv", "--gpa"): mode = a; continue\n'
	+ '    if mode == "--pub": link(pub, os.path.join(src, a))\n'
	+ '    elif mode == "--priv": link(priv, os.path.join(src, a))\n'
	+ '    elif mode == "--gpa": link(priv, os.path.join(gpa, a))\n',
	gp_public_dir / 'libgnomeprint',
	gp_public_dir / 'libgnomeprint/private',
	meson.current_source_dir(),
	meson.current_source_dir() / 'gpa',
	meson.current_build_dir() / 'libgnomeprint-enum-types.h',
	'--pub', nox_headers, font_headers,
	'--priv', nox_private_headers, font_private_headers,
	'--gpa', gpa_private_headers,
	check: true,
)

configure_file(
	input: 'libgnomeprint-2.2.pc.in',
	output: 'libgnomeprint-2.2.pc',
	configuration: {
		'prefix': prefix,
		'exec_prefix': prefix,
		'libdir': libdir,
		'includedir': includedir,
		'VERSION': meson.project_version(),
	},
	install_dir: pkgconfigdir,
)

subdir('transports')
subdir('modules')

gp_build_datadir = meson.project_build_root() / 'data'
gp_build_modulesdir = meson.project_build_root() / 'staged-modules'
gp_staged_modules = custom_target('stage-modules',
	input: gp_transport_modules + gp_backend_modules,
	output: 'staged-modules.stamp',
	build_by_default: true,
	command: [
		python3, '-c',
		'import os, sys\n'
		+ 'stamp, mdir = sys.argv[1], sys.argv[2]\n'
		+ 'tdir = os.path.join(mdir, "transports")\n'
		+ 'os.makedirs(tdir, exist_ok=True)\n'
		+ 'mode = None\n'
		+ 'for a in sys.argv[3:]:\n'
		+ '    if a in ("--t", "--m"): mode = a; continue\n'
		+ '    dst_dir = tdir if mode == "--t" else mdir\n'
		+ '    dst = os.path.join(dst_dir, os.path.basename(a))\n'
		+ '    if os.path.lexists(dst): os.unlink(dst)\n'
		+ '    os.symlink(os.path.abspath(a), dst)\n'
		+ 'open(stamp, "w").close()\n',
		'@OUTPUT@',
		gp_build_modulesdir,
		'--t', gp_transport_modules,
		'--m', gp_backend_modules,
	],
)

libgnomeprint_dep = declare_dependency(
	sources: [gp_enums[1]],
	compile_args: ['-I' + gp_public_dir],
	link_with: libgnomeprint,
	dependencies: [glib_dep, gobject_dep, gmodule_dep, libart_dep, pango_dep, libxml_dep, zlib_dep],
	variables: {
		'build_datadir': gp_build_datadir,
		'build_modulesdir': gp_build_modulesdir,
	},
	version: meson.project_version(),
)
meson.override_dependency('libgnomeprint-2.2', libgnomeprint_dep)
