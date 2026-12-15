foreach m : ['GNOME-GENERIC-PS.xml', 'GNOME-PDF-WRITER.xml']
	configure_file(input: m, output: m, copy: true)
endforeach

install_data(
	'GNOME-GENERIC-PS.xml',
	'GNOME-PDF-WRITER.xml',
	install_dir: gp_data_dir / 'models',
)

meta_model_dir = get_option('metadata-printer') ? gp_data_dir / 'models' : gp_data_dir / 'models/uninstalled'
install_data('GNOME-META.xml', install_dir: meta_model_dir)
