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

pam_distro = get_option('pam_distro')
if pam_distro == 'auto'
  if fs.exists('/etc/pam.d/common-auth')
    pam_distro = 'debian'
  elif fs.exists('/etc/pam.d/password-auth')
    pam_distro = 'redhat'
  elif fs.exists('/etc/pam.d/system-login')
    if fs.exists('/etc/void-release') or fs.exists('/usr/bin/xbps-install')
      pam_distro = 'void'
    else
      pam_distro = 'arch'
    endif
  elif fs.exists('/etc/alpine-release')
    pam_distro = 'alpine'
  elif fs.exists('/etc/pam.d/system-auth')
    pam_distro = 'redhat'
  else
    pam_distro = 'generic'
  endif
endif

if pam_distro == 'debian'
  pam_gdm = 'gdm'
  pam_gdm_autologin = 'gdm-autologin'
else
  pam_gdm = 'gdm.pam.' + pam_distro
  pam_gdm_autologin = 'gdm-autologin.pam.' + pam_distro
endif

install_data(
  pam_gdm,
  rename: ['gdm'],
  install_dir: sysconfdir / 'pam.d',
)

install_data(
  pam_gdm_autologin,
  rename: ['gdm-autologin'],
  install_dir: sysconfdir / 'pam.d',
)

init_system = get_option('init_system')
if init_system == 'auto'
  if fs.exists('/run/systemd/system')
    init_system = 'systemd'
  elif fs.exists('/run/openrc') or fs.exists('/sbin/openrc-run') or fs.exists('/usr/sbin/openrc-run')
    init_system = 'openrc'
  elif fs.exists('/etc/runit') or fs.exists('/run/runit')
    init_system = 'runit'
  elif fs.exists('/etc/init.d')
    init_system = 'sysvinit'
  elif have_systemd
    init_system = 'systemd'
  else
    init_system = 'none'
  endif
endif

gdm_service = configure_file(
  input: 'gdm.service.in',
  output: 'gdm.service',
  configuration: subst,
  install: init_system == 'systemd' or init_system == 'all',
  install_dir: prefix / 'lib/systemd/system',
)

if init_system == 'sysvinit' or init_system == 'all'
  sysv_script = configure_file(
    input: 'gdm.init.sysv.in',
    output: 'gdm.init.sysv',
    configuration: subst,
  )
  install_data(
    sysv_script,
    rename: ['gdm'],
    install_dir: init_system == 'all' ? (datadir / 'gdm/init/sysvinit') : (sysconfdir / 'init.d'),
    install_mode: 'rwxr-xr-x',
  )
endif

if init_system == 'runit' or init_system == 'all'
  runit_run = configure_file(
    input: 'gdm.runit.run.in',
    output: 'gdm.runit.run',
    configuration: subst,
  )
  runit_finish = configure_file(
    input: 'gdm.runit.finish.in',
    output: 'gdm.runit.finish',
    configuration: subst,
  )
  install_data(
    runit_run,
    rename: ['run'],
    install_dir: sysconfdir / 'sv/gdm',
    install_mode: 'rwxr-xr-x',
  )
  install_data(
    runit_finish,
    rename: ['finish'],
    install_dir: sysconfdir / 'sv/gdm',
    install_mode: 'rwxr-xr-x',
  )
endif

if init_system == 'openrc' or init_system == 'all'
  openrc_script = configure_file(
    input: 'gdm.init.openrc.in',
    output: 'gdm.init.openrc',
    configuration: subst,
  )
  install_data(
    openrc_script,
    rename: ['gdm'],
    install_dir: init_system == 'all' ? (datadir / 'gdm/init/openrc') : (sysconfdir / 'init.d'),
    install_mode: 'rwxr-xr-x',
  )
endif

summary({
  'Init system': init_system,
  'PAM style': pam_distro,
  'libsystemd': have_systemd,
}, section: 'GDM')

install_emptydir(sysconfdir / 'dm')
install_emptydir(localstatedir / 'gdm')
install_emptydir(localstatedir / 'log/gdm')
