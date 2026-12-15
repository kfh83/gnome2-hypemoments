shared_module('ecalbackendweather',
  'e-cal-backend-weather-factory.c',
  'e-cal-backend-weather.c',
  'e-weather-source.c',
  'e-weather-source-ccf.c',
  include_directories: [root_inc, calendar_inc, addressbook_inc, libical_src_inc, libical_inc],
  c_args: [
    '-DG_LOG_DOMAIN="libecalbackendweather"',
    '-DWEATHER_DATADIR="@0@"'.format(weatherdatadir),
  ],
  dependencies: [libedata_cal_dep, libsoup_dep],
  install: true,
  install_dir: extensiondir,
  install_rpath: install_rpath,
)

install_data('Locations.xml.in',
  rename: ['Locations.xml'],
  install_dir: weatherdatadir,
)
