backend_args = ['-DG_LOG_DOMAIN="GConf-Backends"']

# gconfd loads the backend named in a source address, such as "xml" in "xml:readwrite:/path".
xml_backend = shared_module('gconfbackend-xml',
	'markup-backend.c',
	'markup-tree.c',
	c_args: backend_args,
	dependencies: gconf_dep,
	install: true,
	install_rpath: install_rpath,
	install_dir: backend_dir,
)
oldxml_sources = files('xml-backend.c', 'xml-cache.c', 'xml-dir.c', 'xml-entry.c')
oldxml_backend = shared_module('gconfbackend-oldxml',
	oldxml_sources,
	c_args: backend_args,
	dependencies: [gconf_dep, libxml_dep],
	install: true,
	install_rpath: install_rpath,
	install_dir: backend_dir,
)

executable('xml-test', 'xml-test.c', oldxml_sources,
	c_args: backend_args,
	dependencies: [gconf_dep, libxml_dep],
)
executable('gconf-merge-tree', 'gconf-merge-tree.c',
	c_args: backend_args,
	dependencies: gconf_dep,
	install: true,
	install_rpath: install_rpath,
)
