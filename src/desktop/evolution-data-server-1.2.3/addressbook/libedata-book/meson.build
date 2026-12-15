edata_book_corba = custom_target('edata-book-corba',
  input: addressbook_idl,
  output: [
    'Evolution-DataServer-Addressbook.h',
    'Evolution-DataServer-Addressbook-common.c',
    'Evolution-DataServer-Addressbook-skels.c',
    'Evolution-DataServer-Addressbook-stubs.c',
  ],
  command: [
    orbit_idl,
    '--output-dir', '@OUTDIR@',
    idl_includes,
    '@INPUT@',
  ],
  install: true,
  install_dir: [privincludedir / 'libedata-book', false, false, false],
)

edata_book_marshal = gnome.genmarshal('e-data-book-marshal',
  sources: 'e-data-book-marshal.list',
  prefix: 'e_data_book_marshal',
)

install_headers(
  'e-book-backend-factory.h',
  'e-book-backend-sexp.h',
  'e-book-backend-summary.h',
  'e-book-backend-sync.h',
  'e-book-backend.h',
  'e-data-book-factory.h',
  'e-data-book-types.h',
  'e-data-book-view.h',
  'e-data-book.h',
  'e-book-backend-cache.h',
  install_dir: privincludedir / 'libedata-book',
)

libedata_book = shared_library('edata-book-1.2',
  edata_book_corba[0],
  edata_book_marshal,
  'e-book-backend-factory.c',
  'e-book-backend-sexp.c',
  'e-book-backend-summary.c',
  'e-book-backend-cache.c',
  'e-book-backend-sync.c',
  'e-book-backend.c',
  'e-data-book-factory.c',
  'e-data-book-view.c',
  'e-data-book.c',
  version: '2.1.1',
  soversion: '2',
  include_directories: [root_inc, addressbook_inc, include_directories('.')],
  c_args: ['-DG_LOG_DOMAIN="libedata-book"'],
  dependencies: [libebook_dep, libedataserver_dep] + eds_book_deps,
  install: true,
  install_rpath: install_rpath,
)

libedata_book_dep = declare_dependency(
  link_with: libedata_book,
  sources: [edata_book_corba[0]],
  include_directories: [root_inc, addressbook_inc, include_directories('.')],
  dependencies: [libebook_dep, libedataserver_dep] + eds_book_deps,
)
meson.override_dependency('libedata-book-1.2', libedata_book_dep)

configure_file(
  input: 'libedata-book.pc.in',
  output: 'libedata-book-' + base_version + '.pc',
  configuration: pc_subst,
  install: true,
  install_dir: libdir / 'pkgconfig',
)
