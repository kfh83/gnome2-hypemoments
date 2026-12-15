install_man('gdm.1')

preinstall = find_program('scrollkeeper-preinstall')

foreach language : ['C', 'de', 'es', 'fr', 'it', 'sv', 'ja', 'ko', 'zh_CN', 'zh_HK', 'zh_TW']
  manual_dir = datadir / 'gnome/help/gdm' / language
  install_data(
    language / 'gdm.xml',
    language / 'legal.xml',
    install_dir: manual_dir,
  )
  if fs.is_dir(language / 'figures')
    install_subdir(language / 'figures', install_dir: manual_dir)
  endif
  custom_target(
    'gdm-' + language + '.omf',
    input: language / 'gdm-@0@.omf'.format(language),
    output: 'gdm-@0@.omf'.format(language),
    command: [preinstall, manual_dir / 'gdm.xml', '@INPUT@', '@OUTPUT@'],
    install: true,
    install_dir: datadir / 'omf/gdm',
  )
endforeach
