daemon_inc = include_directories('.')

daemon_c_args = [
  '-DGDM_SYSCONFDIR_CONFIG_FILE="@0@"'.format(sysconfdir / 'gdm/gdm.conf'),
  '-DGDM_INSTALL_CONFIG_FILE="@0@"'.format(sysconfdir / 'gdm/gdm.conf'),
  '-DGNOMELOCALEDIR="@0@"'.format(datadir / 'locale'),
  '-DLOCALEDIR="@0@"'.format(datadir / 'locale'),
  '-DPAM_PREFIX="@0@"'.format(sysconfdir),
]

daemon_deps = [
  gtk_dep,
  libgnome_dep,
  x11_dep,
  xau_dep,
  xext_dep,
  xdmcp_dep,
  xinerama_dep,
  popt_dep,
  pam_dep,
]
if have_systemd
  daemon_deps += libsystemd_dep
endif

gdm_binary = executable('gdm-binary',
  'gdm.c',
  'display.c',
  'fstype.c',
  'slave.c',
  'server.c',
  'misc.c',
  'auth.c',
  'cookie.c',
  'xdmcp.c',
  'choose.c',
  'filecheck.c',
  'md5.c',
  'verify-pam.c',
  'errorgui.c',
  'gdm-net.c',
  'getvt.c',
  include_directories: [root_inc, daemon_inc, vicious_inc],
  c_args: daemon_c_args,
  link_with: libvicious,
  dependencies: daemon_deps,
  install: true,
  install_dir: sbindir,
  install_rpath: install_rpath,
)

configure_file(
  input: 'gdm.in',
  output: 'gdm',
  configuration: subst,
  install: true,
  install_dir: sbindir,
  install_mode: 'rwxr-xr-x',
)
