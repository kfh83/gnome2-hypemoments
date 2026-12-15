edata_cal_corba = custom_target('edata-cal-corba',
  input: calendar_idl,
  output: [
    'Evolution-DataServer-Calendar.h',
    'Evolution-DataServer-Calendar-common.c',
    'Evolution-DataServer-Calendar-skels.c',
    'Evolution-DataServer-Calendar-stubs.c',
  ],
  command: [
    orbit_idl,
    '--output-dir', '@OUTDIR@',
    idl_includes,
    '@INPUT@',
  ],
  install: true,
  install_dir: [privincludedir / 'libedata-cal', false, false, false],
)

install_headers(
  'e-cal-backend.h',
  'e-cal-backend-cache.h',
  'e-cal-backend-factory.h',
  'e-cal-backend-sync.h',
  'e-cal-backend-util.h',
  'e-cal-backend-sexp.h',
  'e-data-cal.h',
  'e-data-cal-common.h',
  'e-data-cal-factory.h',
  'e-data-cal-view.h',
  install_dir: privincludedir / 'libedata-cal',
)

libedata_cal = shared_library('edata-cal-1.2',
  edata_cal_corba[0],
  libical_gen_headers,
  'e-cal-backend.c',
  'e-cal-backend-cache.c',
  'e-cal-backend-factory.c',
  'e-cal-backend-sexp.c',
  'e-cal-backend-sync.c',
  'e-cal-backend-util.c',
  'e-data-cal.c',
  'e-data-cal-factory.c',
  'e-data-cal-view.c',
  version: '1.2.2',
  soversion: '1',
  include_directories: [root_inc, calendar_inc, libical_src_inc, libical_inc, include_directories('.')],
  c_args: ['-DG_LOG_DOMAIN="libedata-cal"'],
  dependencies: [libecal_dep, libedataserver_dep] + eds_cal_deps,
  install: true,
  install_rpath: install_rpath,
)

libedata_cal_dep = declare_dependency(
  link_with: libedata_cal,
  sources: [edata_cal_corba[0]] + libical_gen_headers,
  include_directories: [root_inc, calendar_inc, libical_src_inc, libical_inc, include_directories('.')],
  dependencies: [libecal_dep, libedataserver_dep] + eds_cal_deps,
)
meson.override_dependency('libedata-cal-1.2', libedata_cal_dep)

configure_file(
  input: 'libedata-cal.pc.in',
  output: 'libedata-cal-' + base_version + '.pc',
  configuration: pc_subst,
  install: true,
  install_dir: libdir / 'pkgconfig',
)
