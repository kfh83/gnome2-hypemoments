shared_module('camelgroupwise',
  'camel-groupwise-provider.c',
  'camel-groupwise-folder.c',
  'camel-groupwise-journal.c',
  'camel-groupwise-store.c',
  'camel-groupwise-summary.c',
  'camel-groupwise-store-summary.c',
  'camel-groupwise-utils.c',
  'camel-groupwise-transport.c',
  include_directories: [root_inc, camel_inc, groupwise_inc, include_directories('../imap')],
  c_args: ['-DG_LOG_DOMAIN="camel-groupwise-provider"'],
  dependencies: [libcamel_provider_dep, libegroupwise_dep, libsoup_dep],
  install: true,
  install_dir: camel_providerdir,
  install_rpath: install_rpath,
)

install_data('libcamelgroupwise.urls', install_dir: camel_providerdir)
