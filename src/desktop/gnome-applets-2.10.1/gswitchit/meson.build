gswitchit_args = ['-DG_LOG_DOMAIN="GSwitchIt"']
if get_option('flags')
	gswitchit_args += '-DENABLE_FLAGS=1'
endif

applet_programs += {'gswitchit': executable('gnome-keyboard-applet',
	'gswitchit-applet.c',
	'switch.c',
	c_args: gswitchit_args,
	include_directories: root_inc,
	dependencies: [applet_deps, glade_dep, xkl_dep, x11_dep],
	link_with: gswitchit_lib,
	install: true,
	install_dir: libexecdir,
	install_rpath: install_rpath,
)}
glade_files += files('gswitchit-plugins.glade', 'gswitchit-properties.glade')
icon_files += files('gswitchit-applet.png', 'gswitchit-properties-capplet.png')
schema_files += files('gswitchit.schemas.in')
server_files += files('GNOME_KeyboardApplet.server.in.in')
ui_files += files('GNOME_GSwitchItApplet.xml')
manuals += {'gswitchit': 'gswitchit/help'}

executable('gswitchit-plugins-capplet',
	'gswitchit-plugins-add.c',
	'gswitchit-plugins.c',
	c_args: gswitchit_args,
	include_directories: root_inc,
	dependencies: [gtk_dep, gnomeui_dep, glade_dep, xkl_dep, x11_dep],
	link_whole: gswitchit_lib,
	export_dynamic: true,
	install: true,
	install_rpath: install_rpath,
)
