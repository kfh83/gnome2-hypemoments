i18n.merge_file(
  input: 'GdmGreeterTheme.desktop.in',
  output: 'GdmGreeterTheme.desktop',
  type: 'desktop',
  po_dir: '../../../../po',
  args: greeter_theme_msgfmt_args,
  install: true,
  install_dir: greeter_themes_dir / 'circles',
)

install_data(
  'circles.xml',
  'background.svg',
  'flower.png',
  'help.png',
  'options.png',
  'screenshot.png',
  install_dir: greeter_themes_dir / 'circles',
)
