eds_server_corba = custom_target('eds-server-corba',
  input: 'Evolution-DataServer.idl',
  output: [
    'Evolution-DataServer.h',
    'Evolution-DataServer-common.c',
    'Evolution-DataServer-skels.c',
    'Evolution-DataServer-stubs.c',
  ],
  command: [
    orbit_idl,
    '--output-dir', '@OUTDIR@',
    '-I', meson.current_source_dir(),
    idl_includes,
    '@INPUT@',
  ],
)

install_data('Evolution-DataServer.idl', install_dir: idldir)

eds_server = executable('evolution-data-server-' + base_version,
  eds_server_corba,
  'server-interface-check.c',
  'server-logging.c',
  'server.c',
  'offline-listener.c',
  include_directories: [root_inc, addressbook_inc, calendar_inc, libical_src_inc, libical_inc, include_directories('.')],
  c_args: [
    '-DG_LOG_DOMAIN="evolution-data-server"',
    '-DPREFIX="@0@"'.format(prefix),
    '-DSYSCONFDIR="@0@"'.format(sysconfdir),
    '-DDATADIR="@0@"'.format(datadir),
    '-DLIBDIR="@0@"'.format(libdir),
    '-DEVOLUTION_LOCALEDIR="@0@"'.format(localedir),
  ],
  dependencies: [libedata_book_dep, libedata_cal_dep, libedataserver_dep, libsoup_dep] + eds_common_deps,
  install: true,
  install_dir: libexecdir,
  install_rpath: install_rpath,
)

server_in = configure_file(
  input: 'GNOME_Evolution_DataServer.server.in.in',
  output: 'GNOME_Evolution_DataServer.server.in',
  configuration: {
    'LIBEXECDIR': libexecdir,
    'VERSION': base_version,
    'INTERFACE_VERSION': base_version,
  },
)

intltool_merge = find_program('intltool-merge')

eds_bonobo_server = custom_target('GNOME_Evolution_DataServer_' + base_version + '.server',
  input: server_in,
  output: 'GNOME_Evolution_DataServer_' + base_version + '.server',
  command: [intltool_merge, '-o', '-u', '-c', meson.current_build_dir() / 'intltool-merge-cache', meson.project_source_root() / 'po', '@INPUT@', '@OUTPUT@'],
  install: true,
  install_dir: serverdir,
)
