themus_args = [
	'-DGNOMECC_GLADE_DIR="@0@"'.format(gladedir),
	'-DDIRECTORY_DIR="@0@"'.format(vfs_vfolders_dir),
	'-DDATA_DIR="@0@"'.format(datadir / 'themus'),
]

theme_method_mod = shared_module('theme-method',
	'theme-method.c',
	c_args: themus_args,
	include_directories: root_inc,
	dependencies: [vfs_dep, vfs_module_dep, libcommon_dep],
	install: true,
	install_dir: vfs_module_dir,
	install_rpath: install_rpath,
)

executable('gnome-theme-thumbnailer',
	'theme-thumbnailer.c',
	c_args: themus_args,
	include_directories: root_inc,
	dependencies: [gdk_dep, gnomeui_dep, metacity_dep, vfs_dep, libcommon_dep],
	install: true,
	install_rpath: install_rpath,
)

executable('themus-theme-applier',
	'themus-theme-applier.c',
	c_args: themus_args,
	include_directories: root_inc,
	dependencies: [gtk_dep, glade_dep, vfs_dep, gnome_dep, libcommon_dep],
	install: true,
	install_rpath: install_rpath,
)

shared_module('nautilus-themus',
	'themus-properties-view.c',
	'themus-properties-main.c',
	c_args: themus_args,
	include_directories: root_inc,
	dependencies: [glib_dep, gtk_dep, nautilus_ext_dep, libcommon_dep],
	install: true,
	install_dir: nautilus_ext_dir,
	install_rpath: install_rpath,
)

install_data('apply-font.glade', install_dir: gladedir)
install_data('theme-method.conf', install_dir: vfs_conf_dir)

custom_target('theme-method.directory',
	input: 'theme-method.directory.in',
	output: 'theme-method.directory',
	command: [merge_command, '--desktop-style'],
	env: merge_env,
	install: true,
	install_dir: vfs_vfolders_dir,
)

schemas += custom_target('themus.schemas',
	input: 'themus.schemas.in',
	output: 'themus.schemas',
	command: [merge_command, '--schemas-style'],
	env: merge_env,
	install: true,
	install_dir: schemadir,
)

themus_desktop_in = configure_file(
	input: 'themus-theme-applier.desktop.in.in',
	output: 'themus-theme-applier.desktop.in',
	configuration: {'VERSION': meson.project_version()},
)
custom_target('themus-theme-applier.desktop',
	input: themus_desktop_in,
	output: 'themus-theme-applier.desktop',
	command: [merge_command, '--desktop-style'],
	env: merge_env,
	install: true,
	install_dir: appsdir,
)
