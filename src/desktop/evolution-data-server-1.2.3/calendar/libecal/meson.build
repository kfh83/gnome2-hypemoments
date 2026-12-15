ecal_corba = custom_target('ecal-corba',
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
  install_dir: [privincludedir / 'libecal', false, false, false],
)

ecal_marshal = gnome.genmarshal('e-cal-marshal',
  sources: 'e-cal-marshal.list',
  prefix: 'e_cal_marshal',
)

install_headers(
  'e-cal.h',
  'e-cal-component.h',
  'e-cal-listener.h',
  'e-cal-recur.h',
  'e-cal-time-util.h',
  'e-cal-types.h',
  'e-cal-util.h',
  'e-cal-view.h',
  'e-cal-view-listener.h',
  install_dir: privincludedir / 'libecal',
)

libecal = shared_library('ecal-1.2',
  ecal_corba,
  ecal_marshal,
  libical_gen_headers,
  'e-cal.c',
  'e-cal-component.c',
  'e-cal-listener.c',
  'e-cal-recur.c',
  'e-cal-time-util.c',
  'e-cal-util.c',
  'e-cal-view.c',
  'e-cal-view-listener.c',
  version: '2.1.1',
  soversion: '2',
  include_directories: [root_inc, calendar_inc, libical_src_inc, libical_inc, include_directories('.')],
  c_args: [
    '-DEVOLUTION_LOCALEDIR="@0@"'.format(localedir),
    '-DG_LOG_DOMAIN="libecal"',
  ],
  link_whole: [libical_evolution, libicalss_evolution, libicalvcal_evolution],
  dependencies: [libedataserver_dep] + eds_cal_deps,
  install: true,
  install_rpath: install_rpath,
)

libecal_dep = declare_dependency(
  link_with: libecal,
  sources: [ecal_corba[0]] + libical_gen_headers,
  include_directories: [root_inc, calendar_inc, libical_src_inc, libical_inc, include_directories('.')],
  dependencies: [libedataserver_dep] + eds_cal_deps,
)
meson.override_dependency('libecal-1.2', libecal_dep)

configure_file(
  input: 'libecal.pc.in',
  output: 'libecal-' + base_version + '.pc',
  configuration: pc_subst,
  install: true,
  install_dir: libdir / 'pkgconfig',
)
