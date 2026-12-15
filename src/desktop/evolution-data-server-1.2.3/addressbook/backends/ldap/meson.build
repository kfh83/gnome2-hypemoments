shared_module('ebookbackendldap',
  'e-book-backend-ldap.c',
  'e-book-backend-ldap-factory.c',
  include_directories: [root_inc, addressbook_inc],
  c_args: ['-DG_LOG_DOMAIN="libebookbackend"'],
  dependencies: [libedata_book_dep, libedataserver_dep, ldap_dep, lber_dep],
  install: true,
  install_dir: extensiondir,
  install_rpath: install_rpath,
)

install_data('evolutionperson.schema', install_dir: privdatadir)
