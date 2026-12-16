project('gnome-applets', 'c',
	version: '2.10.1',
	meson_version: '>= 1.6.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'warning_level=2', 'werror=true'],
)

fs = import('fs')
cc = meson.get_compiler('c')
tools_dir = meson.project_source_root() / '../../../tools'

gettext_package = 'gnome-applets-2.0'

prefix = get_option('prefix')
bindir = prefix / get_option('bindir')
datadir = prefix / get_option('datadir')
includedir = prefix / get_option('includedir')
libdir = prefix / get_option('libdir')
# Installed files in a private prefix name the folder of their libraries, which the dynamic linker doesn't search.
install_rpath = prefix in ['/usr', '/usr/local'] ? '' : libdir
libexecdir = prefix / get_option('libexecdir')
localedir = prefix / get_option('localedir')
sysconfdir = prefix / get_option('sysconfdir')
# The system bus reads its permission files from /usr and /etc only.
bus_policy_dir = {'/usr': datadir, '/usr/local': '/etc'}.get(prefix, sysconfdir) / 'dbus-1/system.d'
pkgdatadir = datadir / 'gnome-applets'
gladedir = pkgdatadir / 'glade'
icondir = datadir / 'icons/hicolor/48x48/apps'
pixmapdir = datadir / 'pixmaps'
schemadir = sysconfdir / 'gconf/schemas'
serverdir = libdir / 'bonobo/servers'
uidir = datadir / 'gnome-2.0/ui'

add_project_arguments(
	cc.get_supported_arguments('-Wmissing-declarations', '-Wmissing-prototypes', '-Wno-unused-parameter'),
	'-fno-strict-aliasing',
	'-DHAVE_CONFIG_H',
	language: 'c',
)

glib_dep = [
	dependency('glib-2.0', version: '>= 2.68'),
	dependency('gobject-2.0'),
]
gio_dep = dependency('gio-2.0')
gtk_dep = dependency('gtk+-2.0', version: '>= 2.24', include_type: 'system')
x11_dep = dependency('x11')
gail_dep = dependency('gail')
glade_dep = dependency('libglade-2.0', version: '>= 2.4.0')
json_dep = dependency('json-glib-1.0')
gnomeui_dep = dependency('libgnomeui-2.0', version: '>= 2.8.0')
gtop_dep = dependency('libgtop-2.0', version: '>= 2.9.4')
panel_dep = dependency('libpanelapplet-2.0', version: '>= 2.9.4')
popt_dep = dependency('popt')
vfs_dep = dependency('gnome-vfs-2.0', version: '>= 2.8.0')
wnck_dep = dependency('libwnck-1.0', version: '>= 2.9.3')
xkl_dep = dependency('libxklavier', version: '>= 5.0')
xml_dep = dependency('libxml-2.0')
math_dep = cc.find_library('m', required: false)
applet_deps = [glib_dep, gtk_dep, panel_dep, gnomeui_dep]

intltool_merge = find_program('intltool-merge')
merge_xml = find_program('merge-xml', 'merge_xml.py', dirs: tools_dir)
msgfmt = find_program('msgfmt')

config = configuration_data()
config.set('ENABLE_NLS', true)
config.set_quoted('DATADIR', datadir)
config.set_quoted('GETTEXT_PACKAGE', gettext_package)
config.set_quoted('GNOMELOCALEDIR', localedir)
config.set_quoted('GNOME_GLADEDIR', gladedir)
config.set_quoted('GNOME_ICONDIR', datadir / 'icons')
config.set_quoted('GNOME_PIXMAPSDIR', pixmapdir)
config.set_quoted('LIBDIR', libdir)
config.set_quoted('PACKAGE', meson.project_name())
config.set_quoted('PREFIX', prefix)
config.set_quoted('SYSCONFDIR', sysconfdir)
config.set_quoted('VERSION', meson.project_version())
# Tells whether the locale names its system of measurement, which glibc does as an enum value.
config.set10('HAVE_NL_MEASUREMENT', cc.has_header_symbol('langinfo.h', '_NL_MEASUREMENT_MEASUREMENT',
	prefix: '#define _GNU_SOURCE'))
configure_file(output: 'config.h', configuration: config)
root_inc = include_directories('.')

# Adds the translations to a file that other programs read.
merge_command = [intltool_merge, '--utf8', '--quiet', '--cache=@PRIVATE_DIR@/cache', meson.current_source_dir() / 'po', '@INPUT@', '@OUTPUT@']
merge_env = {'LC_ALL': 'C.UTF-8'}

# Each folder adds its files to these lists.
glade_files = []
icon_files = []
schema_files = []
server_files = []
ui_files = []
manuals = {}
applet_programs = {}

subdir('common')
subdir('accessx-status')
subdir('battstat')
subdir('charpick')
subdir('cpufreq')
subdir('drivemount')
subdir('geyes')
subdir('gkb-new')
subdir('libgswitchit')
subdir('gswitchit')
subdir('gtik')
subdir('gweather')
subdir('mini-commander')
subdir('mixer')
subdir('modemlights')
subdir('multiload')
subdir('null_applet')
subdir('stickynotes')
subdir('trashapplet')
subdir('tests')

install_data(glade_files, install_dir: gladedir)
install_data(icon_files, install_dir: icondir)
install_data(ui_files, install_dir: uidir)

server_conf = configuration_data({'DATADIR': datadir, 'LIBEXECDIR': libexecdir})
foreach server : server_files
	custom_target(
		input: configure_file(input: server, output: '@BASENAME@', configuration: server_conf),
		output: '@BASENAME@',
		command: [merge_command, '--ba-style'],
		env: merge_env,
		install: true,
		install_dir: serverdir,
	)
endforeach

schemas = []
foreach schema : schema_files
	schemas += custom_target(
		input: schema,
		output: '@BASENAME@',
		command: [merge_command, '--schemas-style'],
		env: merge_env,
		install: true,
		install_dir: schemadir,
	)
endforeach

preinstall = find_program('scrollkeeper-preinstall')
foreach manual, folder : manuals
	foreach language : ['C', 'de', 'es', 'eu', 'fr', 'it', 'ja', 'ko', 'sv', 'uk', 'zh_CN', 'zh_HK', 'zh_TW']
		if not fs.is_dir(folder / language)
			continue
		endif
		manual_dir = datadir / 'gnome/help' / manual / language
		install_data(folder / language / manual + '.xml', folder / language / 'legal.xml', install_dir: manual_dir)
		if fs.is_dir(folder / language / 'figures')
			install_subdir(folder / language / 'figures', install_dir: manual_dir)
		endif
		custom_target(
			input: folder / language / '@0@-@1@.omf'.format(manual, language),
			output: '@PLAINNAME@',
			command: [preinstall, manual_dir / manual + '.xml', '@INPUT@', '@OUTPUT@'],
			install: true,
			install_dir: datadir / 'omf/gnome-applets',
		)
	endforeach
endforeach

install_man(
	'man/cdplayer_applet.1',
	'man/charpick_applet.1',
	'man/drivemount_applet.1',
	'man/geyes_applet.1',
	'man/gkb_applet.1',
	'man/gkb_xmmap.1',
	'man/gtik2_applet.1',
	'man/gweather.1',
	'man/mini_commander_applet.1',
	'man/mixer_applet.1',
	'man/modemlights_applet.1',
	'man/multiload_applet.1',
	'man/screenshooter_applet.1',
	'man/sound-monitor_applet.1',
	'man/whereami_applet.1',
)

subdir('po')

# The settings go where the panel's do. A package that installs into a staging folder has to load these files on the
# user's system itself.
meson.add_install_script(
	find_program('install-schemas', 'install_schemas.py', dirs: tools_dir),
	find_program('gconftool-2').full_path(), sysconfdir, schemas,
	skip_if_destdir: true,
)
meson.add_install_script(
	find_program('env'), 'GCONF_CONFIG_SOURCE=xml:merged:@0@/gconf/gconf.xml.defaults'.format(sysconfdir), install_default_macros,
	skip_if_destdir: true,
)
