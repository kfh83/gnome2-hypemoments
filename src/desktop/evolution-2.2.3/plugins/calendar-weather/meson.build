shared_module('org-gnome-calendar-weather',
	[
		'calendar-weather.c',
	],
	shell_idl[0],
	link_with: [libeutil, libemiscwidgets],
	include_directories: [top_inc, shell_inc, widgets_misc_inc, include_directories('.')],
	c_args: [
		'-DEVOLUTION_GLADEDIR="' + gladedir + '"',
		'-DEVOLUTION_LOCALEDIR="' + localedir + '"',
		'-DEVOLUTION_DATADIR="' + datadir + '"',
		'-DWEATHER_DATADIR="' + weatherdir + '"',
		'-DWEATHER_EDS_DATADIR="' + (datadir / 'evolution-data-server-' + eds_package / 'weather') + '"',
	],
	dependencies: common_deps,
	install: true,
	install_dir: plugindir,
	install_rpath: install_rpath,
)

configure_file(
	input: 'org-gnome-calendar-weather.eplug.in',
	output: 'org-gnome-calendar-weather.eplug',
	configuration: eplug_conf,
	install: true,
	install_dir: plugindir,
)

install_data(
	'category_weather_cloudy_16.png',
	'category_weather_fog_16.png',
	'category_weather_partly_cloudy_16.png',
	'category_weather_rain_16.png',
	'category_weather_snow_16.png',
	'category_weather_sun_16.png',
	'category_weather_tstorm_16.png',
	install_dir: weatherdir,
)
