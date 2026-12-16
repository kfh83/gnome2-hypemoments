session_args = [
	'-DPREFIX="@0@"'.format(prefix),
	'-DSYSCONFDIR="@0@"'.format(sysconfdir),
	'-DBINDIR="@0@"'.format(bindir),
	'-DLIBDIR="@0@"'.format(libdir),
	'-DDATADIR="@0@"'.format(datadir),
	'-DDEFAULTDIR="@0@"'.format(defaultdir),
	'-DGCONF_SANITY_CHECK="@0@"'.format(libexecdir / 'gconf-sanity-check-2'),
	'-DGCONFTOOL_CMD="@0@"'.format(bindir / 'gconftool-2'),
	'-DPOLKIT_AGENT_CMD="@0@"'.format(libexecdir / 'gnome-polkit-agent'),
	'-DRSH_COMMAND="/usr/bin/rsh"',
]
client_deps = [glib_dep, gtk_dep, x11_dep, ice_dep, sm_dep, gconf_dep, gnome_dep, gnomeui_dep, popt_dep]
session_deps = [client_deps, bonobo_dep, xau_dep, xrandr_dep, wrap_dep]

session_enums = gnome.mkenums_simple('gsm-typebuiltins',
	sources: 'gsm-protocol.h',
	identifier_prefix: 'Gsm',
	symbol_prefix: 'gsm',
)
session_marshal = gnome.genmarshal('gsm-marshal', sources: 'gsm-marshal.list', prefix: 'gsm_marshal')

# Programs control the session manager through this.
libprotocol = static_library('gsm-protocol',
	'gsm-protocol.c',
	session_enums,
	session_marshal,
	c_args: session_args,
	include_directories: root_inc,
	dependencies: client_deps,
)

# Everything in the session manager except its start, which the tests use too
libsession = static_library('session',
	'command.c',
	'gdm-logout-action.c',
	'gsm-at-startup.c',
	'gsm-environment.c',
	'gsm-gsd.c',
	'gsm-multiscreen.c',
	'gsm-polkit.c',
	'gsm-power-logind.c',
	'gsm-power.c',
	'gsm-remote-desktop.c',
	'gsm-sound.c',
	'gsm-xrandr.c',
	'ice.c',
	'logout.c',
	'manager.c',
	'prop.c',
	'remote.c',
	'save.c',
	'splash-widget.c',
	'util.c',
	c_args: session_args,
	include_directories: root_inc,
	dependencies: session_deps,
)

gnome_session = executable('gnome-session',
	'main.c',
	c_args: session_args,
	include_directories: root_inc,
	dependencies: session_deps,
	link_with: libsession,
	install: true,
	install_rpath: install_rpath,
)

if polkit_agent_dep.found()
	executable('gnome-polkit-agent',
		'gnome-polkit-agent.c',
		c_args: session_args,
		include_directories: root_inc,
		dependencies: [glib_dep, gtk_dep, polkit_agent_dep],
		install: true,
		install_dir: libexecdir,
		install_rpath: install_rpath,
	)
endif

session_clients = {}
foreach name, sources : {
	'gnome-session-save': ['save-session.c'],
	'gnome-session-remove': ['gsm-remove-client.c'],
	'gnome-session-properties': [
		'gsm-atk.c',
		'gsm-client-editor.c',
		'gsm-client-list.c',
		'gsm-client-row.c',
		'session-names.c',
		'session-properties-capplet.c',
		'session-properties.c',
		'startup-programs.c',
	],
}
	session_clients += {name: executable(name,
		sources,
		session_enums[1],
		c_args: session_args,
		include_directories: root_inc,
		dependencies: client_deps,
		link_with: libprotocol,
		install: true,
		install_rpath: install_rpath,
	)}
endforeach

# Programs for trying the splash screen and the logout dialog
foreach name : ['splash-test', 'logout-test']
	executable(name, name + '.c',
		c_args: session_args,
		include_directories: root_inc,
		dependencies: session_deps,
		link_with: libsession,
	)
endforeach

install_data('gnome-wm', install_dir: bindir, install_mode: 'rwxr-xr-x')
foreach input, output : {'default.in': 'default.session', 'default.wm.in': 'default.wm'}
	configure_file(
		input: input,
		output: output,
		configuration: {'WINDOW_MANAGER': get_option('window_manager')},
		install_dir: defaultdir,
	)
endforeach
# Display managers list the sessions of this folder. They don't have the prefix in their PATH.
session_entry = configure_file(
	input: 'gnome-2.10.desktop.in',
	output: 'gnome-2.10.desktop',
	configuration: {'BINDIR': bindir},
	install_dir: datadir / 'xsessions',
)
install_data('gnome-splash.png', install_dir: datadir / 'pixmaps/splash')
install_data('fonts.conf', install_dir: sysconfdir / 'xdg/gnome-2.10')

custom_target(
	input: configure_file(
		input: 'session-properties.desktop.in.in',
		output: 'session-properties.desktop.in',
		configuration: {'VERSION': meson.project_version()},
	),
	output: 'session-properties.desktop',
	command: [merge_command, '--desktop-style'],
	env: merge_env,
	install: true,
	install_dir: datadir / 'applications',
)
schemas = [custom_target(
	input: 'gnome-session.schemas.in',
	output: 'gnome-session.schemas',
	command: [merge_command, '--schemas-style'],
	env: merge_env,
	install: true,
	install_dir: schemadir,
)]
