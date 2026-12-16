cle_marshal = gnome.genmarshal('e-contact-list-editor-marshal',
	sources: 'e-contact-list-editor-marshal.list',
	prefix: 'e_contact_list_editor_marshal',
)

libecontactlisteditor = shared_library('econtactlisteditor',
	[
		'e-contact-list-editor.c',
		'e-contact-list-model.c',
	],
	cle_marshal,
	shell_idl[0],
	link_with: [libecontacteditor, libeabutil, libeabbookmerging, libeutil, libemiscwidgets, libeshell],
	include_directories: [
		top_inc,
		include_directories('../..'),
		include_directories('../merging'),
		include_directories('../contact-editor'),
		shell_inc,
	],
	c_args: [
		'-DEVOLUTION_GLADEDIR="' + gladedir + '"',
		'-DEVOLUTION_ETSPECDIR="' + etspecdir + '"',
		'-DEVOLUTION_DATADIR="' + datadir + '"',
		'-DEVOLUTION_IMAGESDIR="' + imagesdir + '"',
		'-DEVOLUTION_UIDIR="' + evolutionuidir + '"',
		'-DPREFIX="' + prefix + '"',
		'-DG_LOG_DOMAIN="contact-list-editor"',
	],
	dependencies: common_deps,
	override_options: ['b_lundef=false'],
	install: true,
	install_dir: privlibdir,
	install_rpath: install_rpath,
)

install_data('contact-list-editor.glade', install_dir: gladedir)
install_data('e-contact-list-editor.etspec', install_dir: etspecdir)
