shared_module('camelnntp',
  'camel-nntp-provider.c',
  'camel-nntp-store.c',
  'camel-nntp-folder.c',
  'camel-nntp-stream.c',
  'camel-nntp-summary.c',
  'camel-nntp-store-summary.c',
  include_directories: [root_inc, camel_inc],
  c_args: ['-DG_LOG_DOMAIN="camel-nntp-provider"'],
  dependencies: [libcamel_provider_dep],
  install: true,
  install_dir: camel_providerdir,
  install_rpath: install_rpath,
)

install_data('libcamelnntp.urls', install_dir: camel_providerdir)
