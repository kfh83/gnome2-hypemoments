sample_components += executable('bonobo-sample-controls-2', 'bonobo-sample-controls.c',
	dependencies: bonoboui_dep,
	install: true,
	install_rpath: install_rpath,
	install_dir: samplesdir,
)

server = configure_file(
	input: 'Bonobo_Sample_Controls.server.in.in',
	output: 'Bonobo_Sample_Controls.server.in',
	configuration: {'SAMPLESDIR': samplesdir},
)
custom_target(
	input: server,
	output: 'Bonobo_Sample_Controls.server',
	command: [merge_command, '--ba-style'],
	env: {'LC_ALL': 'C.UTF-8'},
	install: true,
	install_dir: serverdir,
)
