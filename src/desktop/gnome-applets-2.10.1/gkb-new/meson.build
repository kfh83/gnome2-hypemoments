keymaps = host_machine.cpu_family().startswith('sparc') ? 'xmodmap.sun' : 'xmodmap'
install_subdir(keymaps, install_dir: datadir / 'xmodmap', exclude_files: 'base.xml.in', strip_directory: true)
custom_target(
	input: keymaps / 'base.xml.in',
	output: 'base.xml',
	command: [merge_xml, msgfmt, meson.project_source_root() / 'po', '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: datadir / 'xmodmap',
)
