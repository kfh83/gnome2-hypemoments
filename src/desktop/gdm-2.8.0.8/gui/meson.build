gui_inc = include_directories('.')

gui_c_args = [
  '-DPREFIX="@0@"'.format(prefix),
  '-DSYSCONFDIR="@0@"'.format(sysconfdir),
  '-DDATADIR="@0@"'.format(datadir),
  '-DLIBDIR="@0@"'.format(libdir),
  '-DGDM_CONFIG_FILE="@0@"'.format(sysconfdir / 'gdm/gdm.conf'),
  '-DGDM_FACTORY_CONFIG_FILE="@0@"'.format(sysconfdir / 'gdm/factory-gdm.conf'),
  '-DGDM_GLADE_DIR="@0@"'.format(datadir / 'gdm'),
  '-DGNOMELOCALEDIR="@0@"'.format(datadir / 'locale'),
]

libgdmwm = static_library('gdmwm',
  'gdmwm.c',
  include_directories: [root_inc, gui_inc, daemon_inc, vicious_inc],
  c_args: gui_c_args,
  dependencies: [gtk_dep, libgnome_dep, libgnomeui_dep, x11_dep, xinerama_dep],
)

libgdmcommon = static_library('gdmcommon',
  'gdmlanguages.c',
  'gdmuser.c',
  'gdmsession.c',
  'misc.c',
  'gdmcomm.c',
  'gdmcommon.c',
  include_directories: [root_inc, gui_inc, daemon_inc, vicious_inc],
  c_args: gui_c_args,
  dependencies: [gtk_dep, libgnomeui_dep, libglade_dep, x11_dep, xau_dep],
)

gdmchooser = executable('gdmchooser',
  'gdmchooser.c',
  include_directories: [root_inc, gui_inc, daemon_inc, vicious_inc],
  c_args: gui_c_args,
  link_with: [libgdmwm, libgdmcommon, libviciousui],
  dependencies: [gtk_dep, libgnome_dep, libgnomeui_dep, libglade_dep, x11_dep, xdmcp_dep, xinerama_dep, xi_dep, popt_dep],
  export_dynamic: true,
  install: true,
  install_dir: libexecdir,
  install_rpath: install_rpath,
)

gdmlogin = executable('gdmlogin',
  'gdmlogin.c',
  include_directories: [root_inc, gui_inc, daemon_inc, vicious_inc],
  c_args: gui_c_args,
  link_with: [libgdmwm, libgdmcommon, libviciousui_minimal],
  dependencies: [gtk_dep, libgnome_dep, libgnomeui_dep, libglade_dep, x11_dep, xinerama_dep, xi_dep],
  install: true,
  install_dir: libexecdir,
  install_rpath: install_rpath,
)

gdmsetup = executable('gdmsetup',
  'gdmsetup.c',
  include_directories: [root_inc, gui_inc, daemon_inc, vicious_inc],
  c_args: gui_c_args,
  link_with: [libgdmcommon, libviciousui_gnome],
  dependencies: [gtk_dep, libgnome_dep, libgnomeui_dep, libglade_dep, x11_dep, xau_dep],
  export_dynamic: true,
  install: true,
  install_dir: sbindir,
  install_rpath: install_rpath,
)

gdmphotosetup = executable('gdmphotosetup',
  'gdmphotosetup.c',
  include_directories: [root_inc, gui_inc, daemon_inc, vicious_inc],
  c_args: gui_c_args,
  link_with: [libgdmcommon, libviciousui_gnome],
  dependencies: [gtk_dep, libgnome_dep, libgnomeui_dep, libglade_dep],
  export_dynamic: true,
  install: true,
  install_dir: bindir,
  install_rpath: install_rpath,
)

gdmXnestchooser = executable('gdmXnestchooser',
  'gdmXnestchooser.c',
  include_directories: [root_inc, gui_inc, daemon_inc, vicious_inc],
  c_args: gui_c_args,
  link_with: [libgdmcommon, libviciousui_gnome],
  dependencies: [gtk_dep, libgnome_dep, libgnomeui_dep, libglade_dep, x11_dep, xau_dep],
  install: true,
  install_dir: bindir,
  install_rpath: install_rpath,
)

install_symlink('gdmXnest',
  pointing_to: 'gdmXnestchooser',
  install_dir: bindir,
)

gdmflexiserver = executable('gdmflexiserver',
  'gdmflexiserver.c',
  include_directories: [root_inc, gui_inc, daemon_inc, vicious_inc],
  c_args: gui_c_args,
  link_with: [libgdmcommon, libviciousui_gnome],
  dependencies: [gtk_dep, libgnome_dep, libgnomeui_dep, libglade_dep, x11_dep, xau_dep],
  install: true,
  install_dir: bindir,
  install_rpath: install_rpath,
)

gdmdynamic = executable('gdmdynamic',
  'gdmdynamic.c',
  include_directories: [root_inc, gui_inc, daemon_inc, vicious_inc],
  c_args: gui_c_args,
  link_with: [libgdmcommon, libviciousui_gnome],
  dependencies: [gtk_dep, libgnome_dep, libgnomeui_dep, libglade_dep, x11_dep, xau_dep],
  install: true,
  install_dir: bindir,
  install_rpath: install_rpath,
)

foreach desktop : [
  'gdmphotosetup.desktop',
  'gdmsetup.desktop',
  'gdmflexiserver.desktop',
  'gdmflexiserver-xnest.desktop',
]
  i18n.merge_file(
    input: desktop + '.in',
    output: desktop,
    type: 'desktop',
    po_dir: '../po',
    install: true,
    install_dir: datadir / 'applications',
  )
endforeach

install_data(
  'gdmsetup.glade',
  'gdmchooser.glade',
  'gdmphotosetup.glade',
  install_dir: datadir / 'gdm',
)

install_data(
  'login-photo.png',
  install_dir: datadir / 'pixmaps',
)

subdir('greeter')
subdir('modules')
subdir('faces')
