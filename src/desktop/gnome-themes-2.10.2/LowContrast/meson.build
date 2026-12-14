configure_file(
	input: 'gtk-2.0/gtkrc.in',
	output: 'gtkrc',
	configuration: gtkrc_parts,
	install_dir: theme_dir / 'LowContrast/gtk-2.0',
)

i18n.merge_file(input: 'index.theme.in', output: 'index.theme', po_dir: '../po', install_dir: theme_dir / 'LowContrast', kwargs: translated)
