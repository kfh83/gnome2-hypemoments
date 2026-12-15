shared_module('camelsendmail',
  'camel-sendmail-provider.c',
  'camel-sendmail-transport.c',
  include_directories: [root_inc, camel_inc],
  c_args: ['-DG_LOG_DOMAIN="camel-sendmail-provider"'],
  dependencies: [libcamel_provider_dep],
  install: true,
  install_dir: camel_providerdir,
  install_rpath: install_rpath,
)

install_data('libcamelsendmail.urls', install_dir: camel_providerdir)
