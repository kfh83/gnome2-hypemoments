with_display = find_program('with-display')
in_folder = find_program('in-folder')

test_port = executable('test-port',
  'test-port.c',
  include_directories: [root_inc, addressbook_inc, calendar_inc, libical_src_inc, libical_inc, camel_inc],
  dependencies: [
    libedataserver_dep,
    libedataserverui_dep,
    libcamel_provider_dep,
    libebook_dep,
    libecal_dep,
    gtk_dep,
    libglade_dep,
    cc.find_library('dl', required: false),
  ],
)

test_env = environment()
test_env.set('G_DEBUG', 'fatal-warnings')
test_env.set('LIBGLADE_MODULE_PATH',
  libgnomeui_dep.get_variable('glade_modules', default_value: ''),
  dependency('libbonoboui-2.0').get_variable('glade_modules', default_value: ''),
)

test('port',
  in_folder,
  args: [
    with_display,
    test_port,
    meson.project_source_root(),
    eds_bonobo_server,
    libecalbackendfile,
  ],
  env: test_env,
)
