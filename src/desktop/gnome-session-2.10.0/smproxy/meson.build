gnome_smproxy = executable('gnome-smproxy',
	'save.c',
	'smproxy.c',
	include_directories: root_inc,
	dependencies: [glib_dep, x11_dep, xt_dep, xmu_dep, ice_dep, sm_dep, gnome_dep],
	install: true,
	install_rpath: install_rpath,
)
