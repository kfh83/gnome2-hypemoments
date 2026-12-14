project('gtk-engines', 'c',
	version: '2.6.3',
	meson_version: '>= 1.6.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'warning_level=2', 'werror=true'],
)

cc = meson.get_compiler('c')

prefix = get_option('prefix')
libdir = prefix / get_option('libdir')
theme_dir = prefix / get_option('datadir') / 'themes'

add_project_arguments(
	cc.get_supported_arguments('-Wmissing-declarations', '-Wmissing-prototypes', '-Wno-unused-parameter'),
	language: 'c',
)

gtk_dep = dependency('gtk+-2.0', version: '>= 2.24', include_type: 'system')
engine_dir = libdir / 'gtk-2.0' / gtk_dep.get_variable('gtk_binary_version') / 'engines'

subdir('engines')

engine_themes = meson.current_source_dir() / 'themes'

foreach theme : ['Clearlooks', 'Crux', 'Industrial', 'LighthouseBlue', 'Metal', 'Mist', 'Redmond', 'ThinIce']
	install_data('themes' / theme / 'gtk-2.0/gtkrc', install_dir: theme_dir / theme / 'gtk-2.0')
endforeach
install_data('themes/Redmond/gtk/gtkrc', install_dir: theme_dir / 'Redmond/gtk')
install_subdir('engines/crux/pixmaps', install_dir: theme_dir / 'Crux')

configure_file(
	input: 'gtk-engines-2.pc.in',
	output: 'gtk-engines-2.pc',
	configuration: {
		'prefix': prefix,
		'exec_prefix': prefix,
		'libdir': libdir,
		'includedir': prefix / get_option('includedir'),
		'VERSION': meson.project_version(),
	},
	install: true,
	install_dir: libdir / 'pkgconfig',
)
# Themes of other components check for the engines by this name.
meson.override_dependency('gtk-engines-2', declare_dependency(version: meson.project_version()))

subdir('tests')
