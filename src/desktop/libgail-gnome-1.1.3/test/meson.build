dl_dep = cc.find_library('dl', required: false)

executable('test-gail-gnome',
	'test-gail-gnome.c',
	include_directories: [top_inc, include_directories('../gail-gnome')],
	dependencies: gail_gnome_deps + [cspi_dep],
)

test_port = executable('test-port',
	'test-port.c',
	dependencies: [gtk_dep, atk_dep, dl_dep],
)

with_display = find_program('with-display')
test('test-port', with_display,
	args: [test_port.full_path(), gail_gnome_mod.full_path()],
	depends: [gail_gnome_mod],
)
