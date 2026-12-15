icondir = pkgdatadir / 'icons'
tools_args = [
	'-DMETACITY_ICON_DIR="@0@"'.format(icondir),
	'-DMETACITY_LOCALEDIR="@0@"'.format(localedir),
]

foreach name : ['metacity-message', 'metacity-window-demo']
	executable(name, name + '.c',
		c_args: tools_args,
		include_directories: root_inc,
		dependencies: [glib_dep, gtk_dep, x11_deps],
		install: true,
		install_rpath: install_rpath,
	)
endforeach
install_data('metacity-window-demo.png', install_dir: icondir)

# Tools for working on Metacity, which aren't installed
foreach name : ['metacity-mag', 'metacity-grayscale']
	executable(name, name + '.c', include_directories: root_inc, dependencies: [glib_dep, gtk_dep, x11_deps, math_dep])
endforeach
