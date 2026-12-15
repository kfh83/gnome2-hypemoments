groupwise_inc = include_directories('.')

install_headers(
  'e-gw-connection.h',
  'e-gw-container.h',
  'e-gw-message.h',
  'e-gw-item.h',
  'e-gw-sendoptions.h',
  'e-gw-filter.h',
  install_dir: privincludedir / 'groupwise',
)

libegroupwise = shared_library('egroupwise-1.2',
  'e-gw-connection.c',
  'e-gw-container.c',
  'e-gw-item.c',
  'e-gw-sendoptions.c',
  'e-gw-message.c',
  'e-gw-filter.c',
  version: '5.0.1',
  soversion: '5',
  include_directories: [root_inc, groupwise_inc],
  c_args: ['-DG_LOG_DOMAIN="libegroupwise"'],
  dependencies: [libedataserver_dep, libsoup_dep],
  install: true,
  install_rpath: install_rpath,
)

libegroupwise_dep = declare_dependency(
  link_with: libegroupwise,
  include_directories: [groupwise_inc],
  dependencies: [libsoup_dep],
)
meson.override_dependency('libegroupwise-1.2', libegroupwise_dep)

configure_file(
  input: 'libegroupwise.pc.in',
  output: 'libegroupwise-' + base_version + '.pc',
  configuration: pc_subst,
  install: true,
  install_dir: libdir / 'pkgconfig',
)
