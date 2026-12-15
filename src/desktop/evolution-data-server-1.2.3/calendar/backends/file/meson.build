cal_backend_file_inc = include_directories('.')

libecalbackendfile = shared_library('ecalbackendfile',
  'e-cal-backend-file-factory.c',
  'e-cal-backend-file-events.c',
  'e-cal-backend-file-todos.c',
  'e-cal-backend-file.c',
  include_directories: [root_inc, calendar_inc, libical_src_inc, libical_inc, cal_backend_file_inc],
  c_args: ['-DG_LOG_DOMAIN="libecalbackendfile"'],
  dependencies: [libedata_cal_dep],
  install: true,
  install_dir: extensiondir,
  install_rpath: install_rpath,
)
