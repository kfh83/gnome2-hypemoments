i18n.merge_file(
  input: 'GdmGreeterTheme.desktop.in',
  output: 'GdmGreeterTheme.desktop',
  type: 'desktop',
  po_dir: '../../../../po',
  args: greeter_theme_msgfmt_args,
  install: true,
  install_dir: greeter_themes_dir / 'happygnome-list',
)

install_data(
  'happygnome.xml',
  'background.svg',
  'disconnect.png',
  'gnome-logo.png',
  'options.png',
  'screenshot.png',
  'session.png',
  'system.png',
  install_dir: greeter_themes_dir / 'happygnome-list',
)
