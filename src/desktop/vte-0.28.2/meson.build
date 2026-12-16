project('vte-gnome2', 'c',
	version: '0.28.2',
	meson_version: '>= 1.6.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'warning_level=2', 'werror=true'],
)

gnome = import('gnome')
i18n = import('i18n')
pkgconfig = import('pkgconfig')
cc = meson.get_compiler('c')

gettext_package = 'vte-gnome2'

prefix = get_option('prefix')
bindir = prefix / get_option('bindir')
datadir = prefix / get_option('datadir')
includedir = prefix / get_option('includedir')
libdir = prefix / get_option('libdir')
libexecdir = prefix / get_option('libexecdir')
localedir = prefix / get_option('localedir')
install_rpath = prefix in ['/usr', '/usr/local'] ? '' : libdir
termcapdir = datadir / 'vte-gnome2/termcap'
fontdir = datadir / 'vte-gnome2/fonts'

add_project_arguments(
	cc.get_supported_arguments(
		'-Wno-unused-parameter',
		'-Wno-deprecated-declarations',
	),
	'-fno-strict-aliasing',
	'-DHAVE_CONFIG_H',
	language: 'c',
)

glib_dep = [
	dependency('glib-2.0', version: '>= 2.68'),
	dependency('gobject-2.0'),
	dependency('gio-2.0'),
	dependency('gio-unix-2.0'),
]
gtk_dep = dependency('gtk+-2.0', version: '>= 2.24', include_type: 'system')
pango_dep = dependency('pango', version: '>= 1.22', include_type: 'system')
pangoft2_dep = dependency('pangoft2', version: '>= 1.22', include_type: 'system', required: false)
fontconfig_dep = dependency('fontconfig', include_type: 'system', required: false)
cairo_dep = dependency('cairo', include_type: 'system')
x11_dep = dependency('x11')
m_dep = cc.find_library('m', required: false)

# ncurses / tinfo for termcap lookups (optional; vtetc.c also has a built-in fallback)
curses_dep = dependency('tinfo', required: false)
if not curses_dep.found()
	curses_dep = dependency('ncurses', required: false)
endif
if not curses_dep.found()
	curses_dep = cc.find_library('ncurses', required: false)
endif
if not curses_dep.found()
	curses_dep = cc.find_library('tinfo', required: false)
endif

gperf = find_program('gperf')
python3 = find_program('python3')

config = configuration_data()
config.set('ENABLE_NLS', true)
config.set_quoted('GETTEXT_PACKAGE', gettext_package)
config.set_quoted('PACKAGE', 'vte-gnome2')
config.set_quoted('PACKAGE_NAME', 'vte-gnome2')
config.set_quoted('PACKAGE_VERSION', meson.project_version())
config.set_quoted('VERSION', meson.project_version())
config.set_quoted('VTE_DEFAULT_EMULATION', 'xterm-256color')
config.set('GDK_MULTIHEAD_SAFE', 1)
config.set('_GNU_SOURCE', 1)
config.set('STDC_HEADERS', 1)
if fontconfig_dep.found()
	config.set('HAVE_FONTCONFIG', 1)
endif
if pangoft2_dep.found()
	config.set('HAVE_PANGOFT2', 1)
endif

foreach hdr : [
	'sys/select.h',
	'sys/syslimits.h',
	'sys/termios.h',
	'sys/un.h',
	'sys/wait.h',
	'stropts.h',
	'termios.h',
	'wchar.h',
	'locale.h',
	'unistd.h',
	'ncurses.h',
	'term.h',
	'ncurses/curses.h',
	'ncurses/term.h',
	'curses.h',
	'termcap.h',
]
	if cc.has_header(hdr)
		config.set('HAVE_' + hdr.underscorify().to_upper(), 1)
	endif
endforeach

if cc.compiles('#include <sys/ioctl.h>\nint x = TIOCGWINSZ;\n', name: 'TIOCGWINSZ in sys/ioctl.h')
	config.set('GWINSZ_IN_SYS_IOCTL', 1)
endif

foreach fn : [
	'cfmakeraw',
	'fork',
	'setsid',
	'setpgid',
	'getpgid',
	'getpt',
	'grantpt',
	'unlockpt',
	'ptsname',
	'ptsname_r',
	'tcgetattr',
	'tcsetattr',
	'socket',
	'socketpair',
	'recvmsg',
	'ceil',
	'floor',
	'bind_textdomain_codeset',
	'dcgettext',
	'gettext',
]
	if cc.has_function(fn, dependencies: [m_dep])
		config.set('HAVE_' + fn.to_upper(), 1)
	endif
endforeach

if cc.has_type('wint_t', prefix: '#include <wchar.h>')
	config.set('HAVE_WINT_T', 1)
endif

configure_file(output: 'config.h', configuration: config)
root_inc = include_directories('.')

tools_dir = meson.project_source_root() / '../../../tools'
with_display = find_program('with-display', 'with_display.py', dirs: tools_dir)

subdir('src')
subdir('termcaps')
subdir('fonts')
subdir('po')
subdir('tests')
