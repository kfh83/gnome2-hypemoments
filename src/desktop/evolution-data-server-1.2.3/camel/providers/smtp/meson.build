shared_module('camelsmtp',
  'camel-smtp-provider.c',
  'camel-smtp-transport.c',
  include_directories: [root_inc, camel_inc],
  c_args: ['-DG_LOG_DOMAIN="camel-smtp-provider"'],
  dependencies: [libcamel_provider_dep],
  install: true,
  install_dir: camel_providerdir,
  install_rpath: install_rpath,
)

install_data('libcamelsmtp.urls', install_dir: camel_providerdir)
