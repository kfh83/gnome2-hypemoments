version_parts = meson.project_version().split('.')
vteversion_h = configure_file(
	input: 'vteversion.h.in',
	output: 'vteversion.h',
	configuration: {
		'VTE_MAJOR_VERSION': version_parts[0],
		'VTE_MINOR_VERSION': version_parts[1],
		'VTE_MICRO_VERSION': version_parts[2],
	},
	install: true,
	install_dir: includedir / 'vte-gnome2/vte',
)

marshal = gnome.genmarshal('marshal',
	sources: 'marshal.list',
	prefix: '_vte_marshal',
	internal: true,
)

typebuiltins = gnome.mkenums('vtetypebuiltins',
	sources: ['vte.h', 'vtepty.h', 'vtedeprecated.h'],
	h_template: 'vtetypebuiltins.h.template',
	c_template: 'vtetypebuiltins.c.template',
	install_header: true,
	install_dir: includedir / 'vte-gnome2/vte',
)

vteseq_2_h = custom_target('vteseq-2.h',
	input: 'vteseq-2.gperf',
	output: 'vteseq-2.h',
	command: [gperf, '-m', '100', '--no-strlen', '@INPUT@'],
	capture: true,
)

vteseq_n_h = custom_target('vteseq-n.h',
	input: 'vteseq-n.gperf',
	output: 'vteseq-n.h',
	command: [gperf, '-m', '100', '@INPUT@'],
	capture: true,
)

vteseq_list_h = custom_target('vteseq-list.h',
	input: ['vteseq-2.gperf', 'vteseq-n.gperf'],
	output: 'vteseq-list.h',
	command: [
		python3, '-c',
		'''import sys
handlers = set()
for path in sys.argv[1:]:
    with open(path, encoding="utf-8") as f:
        for line in f:
            if line.startswith("#") or "VTE_SEQUENCE_HANDLER(" not in line:
                continue
            idx = line.index("VTE_SEQUENCE_HANDLER(")
            handlers.add(line[idx:].strip())
print("/* Generated file. Do not edit */")
for h in sorted(handlers):
    print(h)
''',
		'@INPUT@',
	],
	capture: true,
)

# Public headers are included as <vte/vte.h> by consumers. Provide a build-tree
# mirror directory or install to <includedir>/vte-gnome2/vte so both subproject
# and installed pkg-config builds resolve <vte/vte.h> cleanly.
vte_public_headers = files(
	'pty.h',
	'reaper.h',
	'vte.h',
	'vteaccess.h',
	'vtepty.h',
	'vtedeprecated.h',
)
install_headers(vte_public_headers, subdir: 'vte-gnome2/vte')

vte_sources = [
	'caps.c',
	'debug.c',
	'iso2022.c',
	'keymap.c',
	'matcher.c',
	'pty.c',
	'reaper.c',
	'ring.c',
	'table.c',
	'trie.c',
	'vte.c',
	'vteaccess.c',
	'vtebg.c',
	'vteconv.c',
	'vtedraw.c',
	'vteimage.c',
	'vteplaceholder.c',
	'vteregex.c',
	'vterowdata.c',
	'vteseq.c',
	'vtestream.c',
	'vtetc.c',
	'vtetree.c',
	'vteunistr.c',
	marshal,
	typebuiltins,
	vteversion_h,
	vteseq_2_h,
	vteseq_n_h,
	vteseq_list_h,
]

vte_c_args = [
	'-DG_LOG_DOMAIN="Vte"',
	'-DDATADIR="@0@"'.format(datadir),
	'-DLIBEXECDIR="@0@"'.format(libexecdir),
	'-DLOCALEDIR="@0@"'.format(localedir),
	'-DTERMCAPDIR="@0@"'.format(termcapdir),
	'-DVTE_FONTDIR="@0@"'.format(fontdir),
	'-DVTE_COMPILATION',
]

vte_deps = [glib_dep, gtk_dep, pango_dep, cairo_dep, x11_dep, m_dep]
if fontconfig_dep.found()
	vte_deps += fontconfig_dep
endif
if pangoft2_dep.found()
	vte_deps += pangoft2_dep
endif
if curses_dep.found()
	vte_deps += curses_dep
endif

libvte = shared_library('vte-gnome2',
	vte_sources,
	version: '0.0.0',
	soversion: '0',
	c_args: vte_c_args,
	include_directories: [root_inc],
	dependencies: vte_deps,
	install: true,
	install_rpath: install_rpath,
)

# Expose <vte/...> headers in build tree for in-tree consumers (gnome-terminal).
vte_header_inc = include_directories('..')

# Create a build-dir vte/ symlink so #include <vte/vte.h> works from build tree
# for both static headers and generated headers (vteversion.h, vtetypebuiltins.h).
vte_staged_headers = []
foreach hdr : ['pty.h', 'reaper.h', 'vte.h', 'vteaccess.h', 'vtepty.h', 'vtedeprecated.h']
	vte_staged_headers += configure_file(
		input: hdr,
		output: hdr,
		copy: true,
	)
endforeach

vte_inc_wrapper = custom_target('vte-header-dir',
	output: 'vte-headers.stamp',
	depends: [typebuiltins[1]],
	command: [
		python3, '-c',
		'''import os, pathlib, sys
outdir = pathlib.Path(sys.argv[1])
link = outdir / "vte"
if not link.exists():
    os.symlink(".", link)
(outdir / "vte-headers.stamp").write_text("ok\\n")
''',
		meson.current_build_dir(),
	],
)

vte_dep = declare_dependency(
	link_with: libvte,
	include_directories: include_directories('.'),
	sources: [vteversion_h, typebuiltins[1], vte_inc_wrapper],
	dependencies: [gtk_dep, pango_dep, cairo_dep, glib_dep],
)
meson.override_dependency('vte-gnome2', vte_dep)

pkgconfig.generate(libvte,
	name: 'vte-gnome2',
	description: 'Modernized GTK 2 VTE terminal widget for GNOME 2.10',
	filebase: 'vte-gnome2',
	subdirs: 'vte-gnome2',
	requires: ['gtk+-2.0', 'gio-2.0'],
)
