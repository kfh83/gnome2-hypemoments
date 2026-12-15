vicious_inc = include_directories('.')

vicious_c_args = [
  '-DGNOMELOCALEDIR="@0@"'.format(datadir / 'locale'),
]

vicious_common_sources = files(
  've-misc.c',
  've-config.c',
  've-signal.c',
)

libvicious = static_library('vicious',
  vicious_common_sources + files('ve-nongnome.c'),
  include_directories: [root_inc, vicious_inc],
  c_args: vicious_c_args,
  dependencies: [glib_dep, gobject_dep],
)

libvicious_gnome = static_library('vicious-gnome',
  vicious_common_sources + files('ve-gnome.c'),
  include_directories: [root_inc, vicious_inc],
  c_args: vicious_c_args,
  dependencies: [glib_dep, gobject_dep, libgnome_dep],
)

libviciousui = static_library('viciousui',
  vicious_common_sources + files('ve-nongnome.c', 'glade-helper.c', 've-miscui.c'),
  include_directories: [root_inc, vicious_inc],
  c_args: vicious_c_args,
  dependencies: [gtk_dep, libglade_dep],
)

libviciousui_gnome = static_library('viciousui-gnome',
  vicious_common_sources + files('ve-gnome.c', 'glade-helper.c', 've-miscui.c'),
  include_directories: [root_inc, vicious_inc],
  c_args: vicious_c_args,
  dependencies: [gtk_dep, libglade_dep, libgnome_dep],
)

libviciousui_minimal = static_library('viciousui-minimal',
  vicious_common_sources + files('ve-nongnome.c', 've-miscui.c'),
  include_directories: [root_inc, vicious_inc],
  c_args: vicious_c_args,
  dependencies: [gtk_dep],
)

test_ve_config = executable('test-ve-config',
  'test-ve-config.c',
  include_directories: [root_inc, vicious_inc],
  c_args: vicious_c_args,
  link_with: libvicious,
  dependencies: [glib_dep, gobject_dep],
)
