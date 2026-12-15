module_c_args = [
  '-DGNOMELOCALEDIR="@0@"'.format(datadir / 'locale'),
]

gtk_modules_dir = libdir / 'gtk-2.0/modules'

libkeymouselistener = shared_module('keymouselistener',
  'keymouselistener.c',
  include_directories: [root_inc, include_directories('.')],
  c_args: module_c_args,
  dependencies: [gtk_dep, libgnomeui_dep, libglade_dep, x11_dep, xi_dep],
  install: true,
  install_dir: gtk_modules_dir,
  install_rpath: install_rpath,
)

libdwellmouselistener = shared_module('dwellmouselistener',
  'dwellmouselistener.c',
  include_directories: [root_inc, include_directories('.')],
  c_args: module_c_args,
  dependencies: [gtk_dep, libgnomeui_dep, libglade_dep, x11_dep, xi_dep],
  install: true,
  install_dir: gtk_modules_dir,
  install_rpath: install_rpath,
)

module_conf_dir = sysconfdir / 'gdm/modules'

foreach cfg : ['AccessKeyMouseEvents', 'AccessDwellMouseEvents']
  configure_file(
    input: cfg + '.in',
    output: cfg,
    configuration: subst,
    install: true,
    install_dir: module_conf_dir,
  )
  configure_file(
    input: cfg + '.in',
    output: 'factory-' + cfg,
    configuration: subst,
    install: true,
    install_dir: module_conf_dir,
  )
endforeach
