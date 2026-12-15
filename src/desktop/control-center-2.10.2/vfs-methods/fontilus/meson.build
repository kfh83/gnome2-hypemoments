fontilus_args = [
	'-DDIRECTORY_DIR="@0@"'.format(vfs_vfolders_dir),
]

font_method_mod = shared_module('font-method',
	'font-method.c',
	c_args: fontilus_args,
	include_directories: root_inc,
	dependencies: [vfs_dep, vfs_module_dep, fontconfig_dep],
	install: true,
	install_dir: vfs_module_dir,
	install_rpath: install_rpath,
)

font_thumbnailer_exe = executable('gnome-thumbnail-font',
	'ftstream-vfs.c',
	'thumbnailer.c',
	c_args: fontilus_args,
	include_directories: root_inc,
	dependencies: [vfs_dep, gdk_pixbuf_dep, freetype_dep],
	install: true,
	install_rpath: install_rpath,
)

executable('gnome-font-viewer',
	'ftstream-vfs.c',
	'font-view.c',
	c_args: fontilus_args,
	include_directories: root_inc,
	dependencies: [vfs_dep, xft_dep, fontconfig_dep, freetype_dep, x11_dep, gtk_dep, gnomeui_dep],
	install: true,
	install_rpath: install_rpath,
)

shared_module('nautilus-fontilus',
	'fontilus-context-menu.c',
	c_args: fontilus_args,
	include_directories: root_inc,
	dependencies: [glib_dep, gtk_dep, gconf_dep, vfs_dep, nautilus_ext_dep],
	install: true,
	install_dir: nautilus_ext_dir,
	install_rpath: install_rpath,
)

install_data('font-method.conf', install_dir: vfs_conf_dir)

custom_target('font-method.directory',
	input: 'font-method.directory.in',
	output: 'font-method.directory',
	command: [merge_command, '--desktop-style'],
	env: merge_env,
	install: true,
	install_dir: vfs_vfolders_dir,
)

schemas += custom_target('fontilus.schemas',
	input: 'fontilus.schemas.in',
	output: 'fontilus.schemas',
	command: [merge_command, '--schemas-style'],
	env: merge_env,
	install: true,
	install_dir: schemadir,
)

font_viewer_desktop_in = configure_file(
	input: 'gnome-font-viewer.desktop.in.in',
	output: 'gnome-font-viewer.desktop.in',
	configuration: {'VERSION': meson.project_version()},
)
custom_target('gnome-font-viewer.desktop',
	input: font_viewer_desktop_in,
	output: 'gnome-font-viewer.desktop',
	command: [merge_command, '--desktop-style'],
	env: merge_env,
	install: true,
	install_dir: appsdir,
)
