in_folder = find_program('in-folder', 'in_folder.py', dirs: tools_dir)
test_env = {
	'LC_ALL': 'C.UTF-8',
	'TZ': 'UTC',
	'G_TEST_SRCDIR': meson.current_source_dir(),
	'GNOME_VFS_MODULE_PATH': vfs_dep.get_variable('modules', default_value: ''),
	'GNOME_VFS_MODULE_CONFIG_PATH': vfs_dep.get_variable('module_config', default_value: ''),
}

helpers_dep = declare_dependency(
	link_with: static_library('test-helpers', 'helpers/fake-bus.c', 'helpers/wait.c', dependencies: gio_dep),
	include_directories: include_directories('helpers'),
	dependencies: gio_dep,
)
# Fake services on a private bus, made from the parts of their interfaces that the applets use
gnome = import('gnome')
skeletons = {}
foreach name : ['network-manager', 'polkit', 'upower']
	skeletons += {name: gnome.gdbus_codegen(name + '-skeletons', 'helpers' / name + '.xml',
		interface_prefix: 'org.freedesktop.',
		namespace: 'Fake',
	)}
endforeach

weather_addresses = []
foreach name : ['METAR', 'ZONE', 'METNO', 'RADAR']
	weather_addresses += '-D@0@_ADDRESS=g_getenv ("TEST_@0@_ADDRESS")'.format(name)
endforeach
test('weather', in_folder, args: executable('test-weather',
	'test-weather.c',
	'../gweather/weather-metar.c',
	'../gweather/weather-metno.c',
	'../gweather/weather-radar.c',
	'../gweather/weather-zone.c',
	'../gweather/weather.c',
	c_args: weather_addresses,
	include_directories: [root_inc, include_directories('../gweather')],
	dependencies: [applet_deps, download_dep, json_read_dep, math_dep],
), env: test_env)

test('json-read', executable('test-json-read',
	'test-json-read.c',
	include_directories: root_inc,
	dependencies: json_read_dep,
), env: test_env)

test('quotes', in_folder, args: executable('test-quotes',
	'test-quotes.c',
	'../gtik/quotes.c',
	c_args: '-DQUOTES_ADDRESS=g_getenv ("TEST_QUOTES_ADDRESS")',
	include_directories: [root_inc, include_directories('../gtik')],
	dependencies: [download_dep, json_read_dep, vfs_dep],
), env: test_env)

with_display = find_program('with-display', 'with_display.py', dirs: tools_dir)
test('gswitchit', with_display, args: executable('test-gswitchit',
	'test-gswitchit.c',
	include_directories: root_inc,
	dependencies: [applet_deps, xkl_dep, x11_dep],
	link_with: gswitchit_lib,
), env: test_env)

test('command-line', in_folder, args: executable('test-command-line',
	'test-command-line.c',
	'../mini-commander/src/cmd_completion.c',
	'../mini-commander/src/macro.c',
	include_directories: [root_inc, include_directories('../mini-commander/src')],
	dependencies: applet_deps,
), env: test_env)

test('battery', executable('test-battery',
	'test-battery.c',
	'../battstat/upower.c',
	skeletons['upower'],
	include_directories: [root_inc, include_directories('../battstat')],
	dependencies: [applet_deps, helpers_dep],
), env: test_env)

test('dial-up', executable('test-dial-up',
	'test-dial-up.c',
	'../modemlights/dial-up.c',
	skeletons['network-manager'],
	include_directories: [root_inc, include_directories('../modemlights')],
	dependencies: helpers_dep,
), env: test_env)

test('cpufreq-selector', in_folder, args: [
	executable('test-cpufreq-selector',
		'test-cpufreq-selector.c',
		skeletons['polkit'],
		include_directories: root_inc,
		dependencies: helpers_dep,
	),
	executable('test-cpufreq-selector-service',
		'../cpufreq/src/cpufreq-selector/cpufreq.c',
		'../cpufreq/src/cpufreq-selector/main.c',
		c_args: '-DCPU_DIR=g_getenv ("TEST_CPU_DIR")',
		include_directories: root_inc,
		dependencies: [gio_dep, dependency('gio-unix-2.0')],
	),
], env: test_env)

# The sound server's protocol is the one that PulseAudio and PipeWire share. The test runs PipeWire's server.
test('mixer', in_folder, args: [
	executable('test-mixer',
		'test-mixer.c',
		'../mixer/mixer.c',
		include_directories: [root_inc, include_directories('../mixer')],
		dependencies: [helpers_dep, pulse_dep],
	),
	find_program('pipewire'),
], env: test_env)
