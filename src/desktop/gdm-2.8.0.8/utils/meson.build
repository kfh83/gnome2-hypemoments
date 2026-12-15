utils_c_args = [
  '-DGDM_CONFIG_FILE="@0@"'.format(sysconfdir / 'gdm/gdm.conf'),
  '-DGDM_FACTORY_CONFIG_FILE="@0@"'.format(sysconfdir / 'gdm/factory-gdm.conf'),
  '-DGDM_GLADE_DIR="@0@"'.format(datadir / 'gdm'),
  '-DGNOMELOCALEDIR="@0@"'.format(datadir / 'locale'),
]

gdmaskpass = executable('gdmaskpass',
  'gdmaskpass.c',
  include_directories: [root_inc, daemon_inc, vicious_inc],
  c_args: utils_c_args,
  dependencies: [gtk_dep, libgnomeui_dep, libglade_dep, pam_dep, pam_misc_dep],
  install: true,
  install_dir: libexecdir,
  install_rpath: install_rpath,
)

gdmopen = executable('gdmopen',
  'gdmopen.c',
  include_directories: [root_inc, daemon_inc, vicious_inc],
  c_args: utils_c_args,
  dependencies: [glib_dep],
  install: true,
  install_dir: libexecdir,
  install_rpath: install_rpath,
)

gdmtranslate = executable('gdmtranslate',
  'gdmtranslate.c',
  include_directories: [root_inc, daemon_inc, vicious_inc],
  c_args: utils_c_args,
  dependencies: [glib_dep],
  install: true,
  install_dir: libexecdir,
  install_rpath: install_rpath,
)
