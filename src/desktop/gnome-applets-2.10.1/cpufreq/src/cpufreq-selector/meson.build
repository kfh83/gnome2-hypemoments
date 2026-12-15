executable('cpufreq-selector', 'cpufreq.c', 'main.c',
	c_args: cpu_dir_arg,
	include_directories: root_inc,
	dependencies: [gio_dep, dependency('gio-unix-2.0')],
	install: true,
	install_dir: libexecdir,
)
configure_file(
	input: 'org.gnome.CPUFreqSelector.service.in',
	output: '@BASENAME@',
	configuration: {'libexecdir': libexecdir},
	install_dir: datadir / 'dbus-1/system-services',
)
install_data('org.gnome.CPUFreqSelector.conf', install_dir: bus_policy_dir)
custom_target(
	input: 'org.gnome.cpufreqselector.policy.in',
	output: '@BASENAME@',
	command: [merge_command, '--xml-style'],
	env: merge_env,
	install: true,
	install_dir: datadir / 'polkit-1/actions',
)
