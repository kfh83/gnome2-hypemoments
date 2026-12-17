project('gdm', 'c',
  version: '2.8.0.8',
  meson_version: '>= 1.6.0',
  default_options: ['warning_level=2', 'werror=true'],
)

cc = meson.get_compiler('c')
fs = import('fs')
i18n = import('i18n')

prefix = get_option('prefix')
bindir = prefix / get_option('bindir')
sbindir = prefix / get_option('sbindir')
libexecdir = prefix / get_option('libexecdir')
libdir = prefix / get_option('libdir')
datadir = prefix / get_option('datadir')
sysconfdir = prefix / get_option('sysconfdir')
localstatedir = prefix / get_option('localstatedir')
mandir = prefix / get_option('mandir')

install_rpath = libdir
gettext_package = 'gdm'

glib_dep = dependency('glib-2.0', version: '>= 2.6.0', include_type: 'system')
gobject_dep = dependency('gobject-2.0', version: '>= 2.6.0', include_type: 'system')
gdk_dep = dependency('gdk-2.0', version: '>= 2.3.0', include_type: 'system')
gdk_pixbuf_dep = dependency('gdk-pixbuf-2.0', version: '>= 2.3.0', include_type: 'system')
pango_dep = dependency('pango', version: '>= 1.3.0', include_type: 'system')
pangoft2_dep = dependency('pangoft2', version: '>= 1.3.0', include_type: 'system')
gtk_dep = dependency('gtk+-2.0', version: '>= 2.3.0', include_type: 'system')
libglade_dep = dependency('libglade-2.0', version: '>= 1.99.2', include_type: 'system')
libgnome_dep = dependency('libgnome-2.0', version: '>= 1.96.0', include_type: 'system')
libgnomeui_dep = dependency('libgnomeui-2.0', version: '>= 1.96.0', include_type: 'system')
libgnomecanvas_dep = dependency('libgnomecanvas-2.0', version: '>= 1.109.0', include_type: 'system')
libxml_dep = dependency('libxml-2.0', version: '>= 2.4.12', include_type: 'system')
libart_dep = dependency('libart-2.0', version: '>= 2.3.11', include_type: 'system')
gnome_compat_dep = dependency('gnome-compat')

x11_dep = dependency('x11')
xau_dep = dependency('xau')
xext_dep = dependency('xext')
xi_dep = dependency('xi')
xdmcp_dep = dependency('xdmcp')
xinerama_dep = dependency('xinerama')
popt_dep = dependency('popt')

pam_dep = cc.find_library('pam')
pam_misc_dep = cc.find_library('pam_misc', required: false)
libsystemd_dep = dependency('libsystemd', required: false)
have_systemd = libsystemd_dep.found()

x_server_prog = find_program('Xorg', 'X', dirs: ['/usr/bin', '/usr/X11R6/bin'], required: false)
if x_server_prog.found()
  x_server = x_server_prog.full_path()
  x_server_path = fs.parent(x_server)
  x_path = x_server_path
else
  x_server = '/usr/bin/Xorg'
  x_server_path = '/usr/bin'
  x_path = '/usr/bin'
endif

x_config_options = '-audit 0'
x_xnest_path = x_server_path
x_xnest_config_options = '-audit 0 -name Xnest'
xevie_option = ''

gdm_user_path = '/bin:/usr/bin'
if bindir != '/bin' and bindir != '/usr/bin'
  gdm_user_path = bindir + ':' + gdm_user_path
endif

halt_command = '/bin/systemctl poweroff;/usr/bin/systemctl poweroff;/bin/loginctl poweroff;/usr/bin/loginctl poweroff;/sbin/poweroff;/usr/sbin/poweroff;/sbin/shutdown -h now;/usr/sbin/shutdown -h now'
reboot_command = '/bin/systemctl reboot;/usr/bin/systemctl reboot;/bin/loginctl reboot;/usr/bin/loginctl reboot;/sbin/reboot;/usr/sbin/reboot;/sbin/shutdown -r now;/usr/sbin/shutdown -r now'
suspend_command = '/bin/systemctl suspend;/usr/bin/systemctl suspend;/bin/loginctl suspend;/usr/bin/loginctl suspend;/usr/bin/zzz;/sbin/zzz;/usr/sbin/pm-suspend'
xsession_shell = '/bin/sh'
sound_program = '/usr/bin/play'

conf = configuration_data()
conf.set_quoted('PACKAGE', 'gdm')
conf.set_quoted('PACKAGE_NAME', 'gdm')
conf.set_quoted('PACKAGE_STRING', 'gdm ' + meson.project_version())
conf.set_quoted('PACKAGE_TARNAME', 'gdm')
conf.set_quoted('PACKAGE_VERSION', meson.project_version())
conf.set_quoted('VERSION', meson.project_version())
conf.set_quoted('GETTEXT_PACKAGE', gettext_package)

conf.set('ENABLE_NLS', 1)
conf.set('HAVE_GETTEXT', 1)
conf.set('HAVE_DCGETTEXT', 1)
conf.set('HAVE_BIND_TEXTDOMAIN_CODESET', 1)
conf.set('HAVE_LC_MESSAGES', 1)
conf.set('HAVE_LOCALE_H', 1)
conf.set('STDC_HEADERS', 1)
conf.set('HAVE_INTTYPES_H', 1)
conf.set('HAVE_MEMORY_H', 1)
conf.set('HAVE_STDINT_H', 1)
conf.set('HAVE_STDLIB_H', 1)
conf.set('HAVE_STRINGS_H', 1)
conf.set('HAVE_STRING_H', 1)
conf.set('HAVE_SYS_SOCKET_H', 1)
conf.set('HAVE_SYS_STAT_H', 1)
conf.set('HAVE_SYS_TYPES_H', 1)
conf.set('HAVE_UNISTD_H', 1)
conf.set('HAVE_DLFCN_H', 1)

if cc.has_header('libgen.h')
  conf.set('HAVE_LIBGEN_H', 1)
endif
if cc.has_header('linux/vt.h')
  conf.set('HAVE_LINUX_VT_H', 1)
endif
if cc.has_header('mntent.h')
  conf.set('FSTYPE_MNTENT', 1)
endif
if cc.has_header('security/pam_appl.h')
  conf.set('HAVE_PAM', 1)
  conf.set('HAVE_LIBPAM', 1)
  conf.set('HAVE_SECURITY_PAM_APPL_H', 1)
endif
if cc.has_header('security/pam_misc.h')
  conf.set('HAVE_SECURITY_PAM_MISC_H', 1)
endif
if cc.has_function('setresuid')
  conf.set('HAVE_SETRESUID', 1)
endif
if cc.has_function('setenv')
  conf.set('HAVE_SETENV', 1)
endif
if cc.has_function('unsetenv')
  conf.set('HAVE_UNSETENV', 1)
endif
if cc.has_function('clearenv')
  conf.set('HAVE_CLEARENV', 1)
endif
if cc.has_function('sched_yield')
  conf.set('HAVE_SCHED_YIELD', 1)
endif
if cc.has_function('stpcpy')
  conf.set('HAVE_STPCPY', 1)
endif

conf.set('HAVE_LIBXDMCP', 1)
conf.set('HAVE_XINERAMA', 1)
conf.set('HAVE_XFREE_XINERAMA', 1)
conf.set('HAVE_XINPUT', 1)
if have_systemd
  conf.set('HAVE_SYSTEMD', 1)
endif

conf.set_quoted('EXPANDED_DATADIR', datadir)
conf.set_quoted('EXPANDED_PIXMAPDIR', datadir / 'pixmaps')
conf.set_quoted('EXPANDED_BINDIR', bindir)
conf.set_quoted('EXPANDED_SBINDIR', sbindir)
conf.set_quoted('EXPANDED_LIBEXECDIR', libexecdir)
conf.set_quoted('EXPANDED_LIBDIR', libdir)
conf.set_quoted('EXPANDED_LOCALEDIR', sysconfdir / 'gdm')
conf.set_quoted('EXPANDED_AUTHDIR', localstatedir / 'gdm')
conf.set_quoted('EXPANDED_LOGDIR', localstatedir / 'log/gdm')
conf.set_quoted('EXPANDED_SYSCONFDIR', sysconfdir)
conf.set_quoted('EXPANDED_SESSDIR', sysconfdir / 'gdm/Sessions')
conf.set_quoted('GDM_CONFIGDIR', sysconfdir / 'gdm')
conf.set_quoted('AT_BINDIR', bindir)
conf.set_quoted('GDM_USER_PATH', gdm_user_path)
conf.set_quoted('HALT_COMMAND', halt_command)
conf.set_quoted('REBOOT_COMMAND', reboot_command)
conf.set_quoted('SUSPEND_COMMAND', suspend_command)
conf.set_quoted('XSESSION_SHELL', xsession_shell)
conf.set_quoted('SOUND_PROGRAM', sound_program)
conf.set_quoted('X_SERVER', x_server)
conf.set_quoted('X_SERVER_PATH', x_server_path)
conf.set_quoted('X_XNEST_PATH', x_xnest_path)
conf.set_quoted('X_XNEST_CONFIG_OPTIONS', x_xnest_config_options)
conf.set_quoted('X_CONFIG_OPTIONS', x_config_options)
conf.set_quoted('X_PATH', x_path)
conf.set_quoted('XEVIE_OPTION', xevie_option)

configure_file(output: 'config.h', configuration: conf)

subst = configuration_data()
subst.set('EXPANDED_DATADIR', datadir)
subst.set('EXPANDED_PIXMAPDIR', datadir / 'pixmaps')
subst.set('EXPANDED_BINDIR', bindir)
subst.set('EXPANDED_SBINDIR', sbindir)
subst.set('EXPANDED_LIBEXECDIR', libexecdir)
subst.set('EXPANDED_LIBDIR', libdir)
subst.set('EXPANDED_LOCALEDIR', sysconfdir / 'gdm')
subst.set('EXPANDED_AUTHDIR', localstatedir / 'gdm')
subst.set('EXPANDED_LOGDIR', localstatedir / 'log/gdm')
subst.set('EXPANDED_SYSCONFDIR', sysconfdir)
subst.set('EXPANDED_SESSDIR', sysconfdir / 'gdm/Sessions')
subst.set('GDM_CONFIGDIR', sysconfdir / 'gdm')
subst.set('AT_BINDIR', bindir)
subst.set('GDM_USER_PATH', gdm_user_path)
subst.set('HALT_COMMAND', halt_command)
subst.set('REBOOT_COMMAND', reboot_command)
subst.set('SUSPEND_COMMAND', suspend_command)
subst.set('XSESSION_SHELL', xsession_shell)
subst.set('SOUND_PROGRAM', sound_program)
subst.set('X_SERVER', x_server)
subst.set('X_SERVER_PATH', x_server_path)
subst.set('X_XNEST_PATH', x_xnest_path)
subst.set('X_XNEST_CONFIG_OPTIONS', x_xnest_config_options)
subst.set('X_CONFIG_OPTIONS', x_config_options)
subst.set('X_PATH', x_path)
subst.set('XEVIE_OPTION', xevie_option)
subst.set('SYSTEMD_SERVICE_TYPE', have_systemd ? 'notify' : 'simple')

add_project_arguments(
  '-D_GNU_SOURCE',
  '-Wno-unused-parameter',
  language: 'c',
)

root_inc = include_directories('.')

foreach script : ['gdm-stop', 'gdm-restart', 'gdm-safe-restart']
  configure_file(
    input: script + '.in',
    output: script,
    configuration: subst,
    install: true,
    install_dir: sbindir,
    install_mode: 'rwxr-xr-x',
  )
endforeach

subdir('vicious-extensions')
subdir('daemon')
subdir('gui')
subdir('utils')
subdir('config')
subdir('pixmaps')
subdir('docs')
subdir('po')
subdir('tests')
