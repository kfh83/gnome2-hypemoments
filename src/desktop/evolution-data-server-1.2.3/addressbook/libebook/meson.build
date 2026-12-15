ebook_corba = custom_target('ebook-corba',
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
  install_dir: [privincludedir / 'libebook', false, false, false],
)

ebook_marshal = gnome.genmarshal('e-book-marshal',
  sources: 'e-book-marshal.list',
  prefix: 'e_book_marshal',
)

install_headers(
  'e-address-western.h',
  'e-book-listener.h',
  'e-book-query.h',
  'e-book-view-listener.h',
  'e-book-view.h',
  'e-book-types.h',
  'e-book.h',
  'e-contact.h',
  'e-destination.h',
  'e-name-western.h',
  'e-name-western-tables.h',
  'e-vcard.h',
  install_dir: privincludedir / 'libebook',
)

libebook = shared_library('ebook-1.2',
  ebook_corba,
  ebook_marshal,
  'e-address-western.c',
  'e-book-listener.c',
  'e-book-query.c',
  'e-book-view-listener.c',
  'e-book-view.c',
  'e-book.c',
  'e-contact.c',
  'e-destination.c',
  'e-name-western.c',
  'e-vcard.c',
  version: '3.1.2',
  soversion: '3',
  include_directories: [root_inc, addressbook_inc, include_directories('.')],
  c_args: [
    '-DEVOLUTION_LOCALEDIR="@0@"'.format(localedir),
    '-DG_LOG_DOMAIN="libebook"',
  ],
  dependencies: [libedataserver_dep, libcamel_dep] + eds_book_deps,
  install: true,
  install_rpath: install_rpath,
)

libebook_dep = declare_dependency(
  link_with: libebook,
  sources: [ebook_corba[0]],
  include_directories: [root_inc, addressbook_inc, include_directories('.')],
  dependencies: [libedataserver_dep] + eds_book_deps,
)
meson.override_dependency('libebook-1.2', libebook_dep)

configure_file(
  input: 'libebook.pc.in',
  output: 'libebook-' + base_version + '.pc',
  configuration: pc_subst,
  install: true,
  install_dir: libdir / 'pkgconfig',
)
