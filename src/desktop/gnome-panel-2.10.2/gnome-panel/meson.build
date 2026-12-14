panel_args = [
	standard_args,
	'-DPANEL_DEBUG',
	'-DGLADEDIR="@0@"'.format(gladedir),
	'-DICONDIR="@0@"'.format(pixmapdir),
	'-DMENU_I_KNOW_THIS_IS_UNSTABLE',
]
panel_deps = [
	glib_dep, gtk_dep, x11_dep, orbit_dep, gconf_dep, bonoboui_dep, libglade_dep, gnomeui_dep, vfs_dep, desktop_dep, menu_dep, popt_dep,
	dependency('libgnomecanvas-2.0', include_type: 'system'),
	cc.find_library('m', required: false),
]

panel_enums = gnome.mkenums('panel-typebuiltins',
	sources: ['panel-enums.h', 'panel-types.h'],
	h_template: 'panel-typebuiltins.h.in',
	c_template: 'panel-typebuiltins.c.in',
)
panel_marshal = gnome.genmarshal('panel-marshal', sources: 'panel-marshal.list', prefix: 'panel_marshal')

# The parts that both programs use
panel_common = static_library('panel-common',
	'nothing.c',
	'panel-util.c',
	'xstuff.c',
	panel_idl[0],
	c_args: panel_args,
	include_directories: [root_inc, idl_inc],
	dependencies: panel_deps,
)

# These files read their interface descriptions from the folders that the arguments name.
panel_interface_sources = files(
	'panel-applet-frame.c',
	'panel-properties-dialog.c',
	'panel-run-dialog.c',
)
panel_generated = [panel_enums[1], panel_idl[0]]
# Everything else in the panel, which the tests use too
libpanel = static_library('panel',
	'applet.c',
	'button-widget.c',
	'drawer.c',
	'egg-recent-item.c',
	'egg-recent-model.c',
	'egg-recent-util.c',
	'egg-recent-view-gtk.c',
	'egg-recent-view.c',
	'eggaccelerators.c',
	'launcher.c',
	'menu.c',
	'panel-a11y.c',
	'panel-action-button.c',
	'panel-action-protocol.c',
	'panel-addto.c',
	'panel-background-monitor.c',
	'panel-background.c',
	'panel-bindings.c',
	'panel-compatibility.c',
	'panel-config-global.c',
	'panel-context-menu.c',
	'panel-force-quit.c',
	'panel-frame.c',
	'panel-gconf.c',
	'panel-gdk-pixbuf-extensions.c',
	'panel-lockdown.c',
	'panel-menu-bar.c',
	'panel-menu-button.c',
	'panel-menu-items.c',
	'panel-multiscreen.c',
	'panel-profile.c',
	'panel-recent.c',
	'panel-run-completion.c',
	'panel-session.c',
	'panel-shell.c',
	'panel-stock-icons.c',
	'panel-struts.c',
	'panel-toplevel.c',
	'panel-widget.c',
	'panel-xutils.c',
	'panel.c',
	panel_enums,
	panel_marshal,
	panel_idl,
	c_args: panel_args,
	include_directories: [root_inc, idl_inc],
	dependencies: panel_deps,
	link_with: panel_common,
)

executable('gnome-panel',
	'main.c',
	panel_interface_sources,
	panel_generated,
	c_args: panel_args,
	include_directories: [root_inc, idl_inc],
	dependencies: panel_deps,
	link_with: libpanel,
	export_dynamic: true,
	install: true,
	install_rpath: install_rpath,
)

executable('gnome-desktop-item-edit',
	'gnome-desktop-item-edit.c',
	'menu-ditem.c',
	panel_idl[0],
	c_args: panel_args,
	include_directories: [root_inc, idl_inc],
	dependencies: panel_deps,
	link_with: panel_common,
	export_dynamic: true,
	install: true,
	install_rpath: install_rpath,
)

install_data('panel-properties-dialog.glade', 'panel-run-dialog.glade', install_dir: gladedir)
install_data('GNOME_Panel_Popup.xml', install_dir: uidir)
install_data('gnome-panelrc', install_dir: datadir)

custom_target(
	input: 'GNOME_Panel.server.in',
	output: 'GNOME_Panel.server',
	command: [merge_command, '--ba-style'],
	env: merge_env,
	install: true,
	install_dir: serverdir,
)
foreach name : ['panel-general', 'panel-global', 'panel-object', 'panel-toplevel']
	schemas += custom_target(
		input: name + '.schemas.in',
		output: name + '.schemas',
		command: [merge_command, '--schemas-style'],
		env: merge_env,
		install: true,
		install_dir: schemadir,
	)
endforeach
install_data('panel-compatibility.schemas', install_dir: schemadir)
panel_default_setup = configure_file(
	input: 'panel-default-setup.entries.in',
	output: 'panel-default-setup.entries',
	configuration: {'DATADIR': datadir},
	install_dir: schemadir,
)
