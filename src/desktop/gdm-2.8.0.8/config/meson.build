gdm_conf_dir = sysconfdir / 'gdm'

gdm_conf = configure_file(
  input: 'gdm.conf.in',
  output: 'gdm.conf',
  configuration: subst,
  install: true,
  install_dir: gdm_conf_dir,
)

configure_file(
  input: 'gdm.conf.in',
  output: 'factory-gdm.conf',
  configuration: subst,
  install: true,
  install_dir: gdm_conf_dir,
)

configure_file(
  input: 'Xsession.in',
  output: 'Xsession',
  configuration: subst,
  install: true,
  install_dir: gdm_conf_dir,
  install_mode: 'rwxr-xr-x',
)

install_data(
  'XKeepsCrashing',
  install_dir: gdm_conf_dir,
  install_mode: 'rwxr-xr-x',
)

install_data(
  'locale.alias',
  install_dir: gdm_conf_dir,
)

init_script = configure_file(
  input: 'Init.in',
  output: 'Init',
  configuration: subst,
)
install_data(
  init_script,
  rename: ['Default'],
  install_dir: gdm_conf_dir / 'Init',
  install_mode: 'rwxr-xr-x',
)

install_data(
  'PostLogin',
  rename: ['Default.sample'],
  install_dir: gdm_conf_dir / 'PostLogin',
  install_mode: 'rwxr-xr-x',
)

presession_script = configure_file(
  input: 'PreSession.in',
  output: 'PreSession',
  configuration: subst,
)
install_data(
  presession_script,
  rename: ['Default'],
  install_dir: gdm_conf_dir / 'PreSession',
  install_mode: 'rwxr-xr-x',
)

postsession_script = configure_file(
  input: 'PostSession.in',
  output: 'PostSession',
  configuration: subst,
)
install_data(
  postsession_script,
  rename: ['Default'],
  install_dir: gdm_conf_dir / 'PostSession',
  install_mode: 'rwxr-xr-x',
)

i18n.merge_file(
  input: 'default.desktop.in',
  output: 'default.desktop',
  type: 'desktop',
  po_dir: '../po',
  install: true,
  install_dir: datadir / 'gdm/BuiltInSessions',
)

i18n.merge_file(
  input: 'gnome.desktop.in',
  output: 'gnome.desktop',
  type: 'desktop',
  po_dir: '../po',
  install: true,
  install_dir: datadir / 'xsessions',
)

install_data(
  'gdm',
  'gdm-autologin',
  install_dir: sysconfdir / 'pam.d',
)

gdm_service = configure_file(
  input: 'gdm.service.in',
  output: 'gdm.service',
  configuration: subst,
  install: true,
  install_dir: prefix / 'lib/systemd/system',
)

install_emptydir(sysconfdir / 'dm')
install_emptydir(localstatedir / 'gdm')
install_emptydir(localstatedir / 'log/gdm')
