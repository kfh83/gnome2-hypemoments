in_folder = find_program('in-folder')

test_port = executable('test-port',
	['test-port.cc'],
	link_with: [libdashercore, libdasherlm, libdasheralphabet],
	include_directories: [top_inc, common_inc, core_inc],
	cpp_args: dasher_defs + ['-DSYS_RC_DIR="@0@"'.format(meson.project_source_root() / 'Data/system.rc')],
	dependencies: [glib_dep, expat_dep, m_dep],
)

test('port',
	in_folder,
	args: [test_port],
	suite: 'dasher',
)
