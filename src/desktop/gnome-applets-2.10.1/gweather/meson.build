applet_programs += {'gweather': executable('gweather-applet-2',
	'gweather-about.c',
	'gweather-applet.c',
	'gweather-dialog.c',
	'gweather-pref.c',
	'gweather-xml.c',
	'main.c',
	'weather-metar.c',
	'weather-metno.c',
	'weather-radar.c',
	'weather-zone.c',
	'weather.c',
	c_args: '-DGWEATHER_XML_LOCATION="@0@/"'.format(pkgdatadir / 'gweather'),
	include_directories: root_inc,
	dependencies: [applet_deps, download_dep, json_read_dep, xml_dep, math_dep],
	install: true,
	install_dir: libexecdir,
	install_rpath: install_rpath,
)}
schema_files += files('gweather.schemas.in')
server_files += files('GNOME_GWeatherApplet_Factory.server.in.in')
ui_files += files('GNOME_GWeatherApplet.xml')
manuals += {'gweather': 'gweather/docs'}
install_data('Locations.xml', 'locations.dtd', install_dir: pkgdatadir / 'gweather')
