eds_ui_marshal = gnome.genmarshal('e-data-server-ui-marshal',
  sources: 'e-data-server-ui-marshal.list',
  prefix: 'e_data_server_ui_marshal',
)

install_headers(
  'e-categories-dialog.h',
  'e-destination-store.h',
  'e-book-auth-util.h',
  'e-contact-store.h',
  'e-name-selector.h',
  'e-name-selector-dialog.h',
  'e-name-selector-entry.h',
  'e-name-selector-model.h',
  'e-passwords.h',
  'e-source-selector.h',
  'e-source-selector-dialog.h',
  'e-source-option-menu.h',
  'e-tree-model-generator.h',
  install_dir: privincludedir / 'libedataserverui',
)

libedataserverui = shared_library('edataserverui-1.2',
  eds_ui_marshal,
  'e-categories-dialog.c',
  'e-destination-store.c',
  'e-book-auth-util.c',
  'e-contact-store.c',
  'e-name-selector.c',
  'e-name-selector-dialog.c',
  'e-name-selector-entry.c',
  'e-name-selector-model.c',
  'e-passwords.c',
  'e-source-selector.c',
  'e-source-selector-dialog.c',
  'e-source-option-menu.c',
  'e-tree-model-generator.c',
  version: '4.1.3',
  soversion: '4',
  include_directories: [root_inc, addressbook_inc, include_directories('.')],
  c_args: [
    '-DG_LOG_DOMAIN="e-data-server-ui"',
    '-DE_DATA_SERVER_UI_GLADEDIR="@0@"'.format(gladedir),
  ],
  dependencies: [libebook_dep, libedataserver_dep] + eds_ui_deps,
  install: true,
  install_rpath: install_rpath,
)

libedataserverui_dep = declare_dependency(
  link_with: libedataserverui,
  include_directories: [root_inc, include_directories('.')],
  dependencies: [libebook_dep, libedataserver_dep] + eds_ui_deps,
)
meson.override_dependency('libedataserverui-1.2', libedataserverui_dep)

configure_file(
  input: 'libedataserverui.pc.in',
  output: 'libedataserverui-' + base_version + '.pc',
  configuration: pc_subst,
  install: true,
  install_dir: libdir / 'pkgconfig',
)

install_data(
  'e-categories-dialog.glade',
  'e-name-selector-dialog.glade',
  install_dir: gladedir,
)
