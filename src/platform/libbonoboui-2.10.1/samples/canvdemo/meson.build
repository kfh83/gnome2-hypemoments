executable('canvas-demo', 'main.c', dependencies: bonoboui_dep)
# The installed .server file names these two, so they are installed as well.
sample_components = []
foreach name : ['circle', 'square']
	sample_components += executable(name, name + '.c',
		dependencies: bonoboui_dep,
		install: true,
		install_rpath: install_rpath,
		install_dir: samplesdir,
	)
endforeach

server = configure_file(
	input: 'CanvDemo.server.in.in',
	output: 'CanvDemo.server.in',
	configuration: {'SAMPLESDIR': samplesdir},
)
custom_target(
	input: server,
	output: 'CanvDemo.server',
	command: [merge_command, '--ba-style'],
	env: {'LC_ALL': 'C.UTF-8'},
	install: true,
	install_dir: serverdir,
)
