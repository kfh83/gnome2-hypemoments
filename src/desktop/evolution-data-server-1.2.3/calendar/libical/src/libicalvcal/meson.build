vcc_c = custom_target('vcc',
  input: 'vcc.y',
  output: 'vcc.c',
  command: [bison, '-Wnone', '-o', '@OUTPUT@', '@INPUT@'],
)

install_headers(
  'icalvcal.h',
  'port.h',
  'vcc.h',
  'vobject.h',
  'vcaltmp.h',
  install_dir: privincludedir / 'libical',
)

libicalvcal_evolution = static_library('icalvcal-evolution',
  libical_gen_headers,
  vcc_c,
  'icalvcal.c',
  'vobject.c',
  'vcaltmp.c',
  include_directories: [libical_top_inc, libical_src_inc, libical_inc, include_directories('.')],
  c_args: ['-D_REENTRANT'],
  dependencies: [threads_dep],
  pic: true,
)
