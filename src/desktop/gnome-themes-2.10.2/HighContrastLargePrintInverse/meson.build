configure_file(
	input: 'gtk-2.0/gtkrc.in',
	output: 'gtkrc',
	configuration: gtkrc_parts,
	install_dir: theme_dir / 'HighContrastLargePrintInverse/gtk-2.0',
)

index = configure_file(
	input: 'index.theme.in.in',
	output: 'index.theme.in',
	configuration: large_print_fonts,
)
i18n.merge_file(input: index, output: 'index.theme', po_dir: '../po', install_dir: theme_dir / 'HighContrastLargePrintInverse', kwargs: translated)
