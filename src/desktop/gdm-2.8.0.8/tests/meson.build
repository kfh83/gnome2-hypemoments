with_display = find_program('with-display')
in_folder = find_program('in-folder')

test_port = executable('test-port',
  'test-port.c',
  '../daemon/md5.c',
  include_directories: [root_inc, daemon_inc, vicious_inc],
  link_with: libvicious,
  dependencies: [gtk_dep, libglade_dep, gnome_compat_dep, cc.find_library('dl', required: false)],
)

test_env = environment()
test_env.set('G_DEBUG', 'fatal-warnings')
test_env.set('LIBGLADE_MODULE_PATH',
  libgnomeui_dep.get_variable('glade_modules', default_value: ''),
  dependency('libbonoboui-2.0').get_variable('glade_modules', default_value: ''),
)

test('port',
  with_display,
  args: [
    test_port,
    gdm_conf,
    gdm_service,
    gdm_binary,
    meson.project_source_root(),
    libkeymouselistener,
    libdwellmouselistener,
  ],
  env: test_env,
)

test('ve-config',
  in_folder,
  args: [
    'sh', '-c',
    'cp "$1" "$TEST_FOLDER/gdm.conf" && "$0" "$TEST_FOLDER/gdm.conf" >/dev/null',
    test_ve_config,
    gdm_conf,
  ],
  env: ['G_DEBUG=fatal-warnings'],
)
