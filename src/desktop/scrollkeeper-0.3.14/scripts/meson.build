executable('scrollkeeper-gen-seriesid', 'gen-docuid.c', paths_source,
	c_args: installed_paths,
	link_with: library,
	dependencies: [library_deps, dependency('uuid')],
	include_directories: include_dirs,
	install: true,
)

# The tests make the same scripts with other paths.
scripts = []
foreach name, details : {
	'scrollkeeper-config': ['scrollkeeper-config.in', {}],
	'scrollkeeper-get-toc-from-id': ['scrollkeeper-get-toc-from-id.in', {}],
	'scrollkeeper-rebuilddb': ['scrollkeeper-rebuilddb.in', {}],
	'scrollkeeper-get-content-list': ['scrollkeeper-get-list.in', {'file': 'scrollkeeper_cl.xml'}],
	'scrollkeeper-get-extended-content-list': ['scrollkeeper-get-list.in', {'file': 'scrollkeeper_extended_cl.xml'}],
	'scrollkeeper-get-toc-from-docpath': ['scrollkeeper-get-from-docpath.in',
		{'type': 'TOC', 'missing': 'No table of content available for this document.'}],
	'scrollkeeper-get-index-from-docpath': ['scrollkeeper-get-from-docpath.in',
		{'type': 'index', 'missing': 'No index available for this path!!!'}],
}
	scripts += {'name': name, 'input': files(details[0]), 'values': details[1] + {'name': name}}
endforeach

foreach script : scripts
	configure_file(
		input: script['input'],
		output: script['name'],
		configuration: script_paths + script['values'],
		install_dir: bindir,
	)
endforeach
