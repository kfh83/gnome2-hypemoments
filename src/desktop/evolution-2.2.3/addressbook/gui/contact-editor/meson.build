ce_marshal = gnome.genmarshal('e-contact-editor-marshal',
	sources: 'e-contact-editor-marshal.list',
	prefix: 'e_contact_editor_marshal',
)

libecontacteditor = shared_library('econtacteditor',
	[
		'eab-editor.c',
		'e-contact-editor-im.c',
		'e-contact-editor-address.c',
		'e-contact-editor-fullname.c',
		'e-contact-editor.c',
		'e-contact-quick-add.c',
	],
	ce_marshal,
	shell_idl[0],
	link_with: [libeabutil, libeabbookmerging, libeutil, libemiscwidgets, libeshell],
	include_directories: [
		top_inc,
		include_directories('../..'),
		include_directories('../merging'),
		shell_inc,
	],
	c_args: [
		'-DEVOLUTION_GLADEDIR="' + gladedir + '"',
		'-DEVOLUTION_DATADIR="' + datadir + '"',
		'-DEVOLUTION_IMAGESDIR="' + imagesdir + '"',
		'-DEVOLUTION_UIDIR="' + evolutionuidir + '"',
		'-DPREFIX="' + prefix + '"',
		'-DG_LOG_DOMAIN="contact-editor"',
	],
	dependencies: common_deps,
	override_options: ['b_lundef=false'],
	install: true,
	install_dir: privlibdir,
	install_rpath: install_rpath,
)

install_data(
	'im.glade',
	'contact-editor.glade',
	'fulladdr.glade',
	'fullname.glade',
	install_dir: gladedir,
)
