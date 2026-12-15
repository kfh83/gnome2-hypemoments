shared_module('camelpop3',
  'camel-pop3-engine.c',
  'camel-pop3-folder.c',
  'camel-pop3-provider.c',
  'camel-pop3-stream.c',
  'camel-pop3-store.c',
  include_directories: [root_inc, camel_inc],
  c_args: ['-DG_LOG_DOMAIN="camel-pop3-provider"'],
  dependencies: [libcamel_provider_dep],
  install: true,
  install_dir: camel_providerdir,
  install_rpath: install_rpath,
)

install_data('libcamelpop3.urls', install_dir: camel_providerdir)
