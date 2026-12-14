# The programs and scripts again, with paths inside the build and the source folder
state_dir = meson.current_build_dir() / 'state'
test_paths = [
	'-DSK_LOCALE_DIR="@0@"'.format(meson.project_build_root() / 'po'),
	'-DSK_DATABASE_DIR="@0@"'.format(state_dir / 'database'),
	'-DSK_TEMPLATE_DIR="@0@"'.format(templates.full_path()),
	'-DSK_STYLESHEET_DIR="@0@"'.format(meson.project_source_root() / 'extract/stylesheets'),
	'-DSK_DTD_DIR="@0@"'.format(meson.project_source_root() / 'extract/dtds'),
	'-DSK_OMF_DIR="@0@"'.format(state_dir / 'omf'),
	'-DSK_CONFIG_FILE="@0@"'.format(state_dir / 'scrollkeeper.conf'),
	'-DSK_LOG_FILE="@0@"'.format(state_dir / 'scrollkeeper.log'),
]

test_programs = [templates]
foreach name, source : programs
	test_programs += executable(name, source, paths_source,
		c_args: test_paths,
		link_with: library,
		dependencies: library_deps,
		include_directories: include_dirs,
	)
endforeach

foreach script : scripts
	configure_file(
		input: script['input'],
		output: script['name'],
		configuration: script_paths + script['values'] + {
			'bindir': meson.current_build_dir(),
			'pkglocalstatedir': state_dir / 'database',
			'log_file': state_dir / 'scrollkeeper.log',
		},
		install: false,
	)
endforeach

test('scrollkeeper', python,
	args: [files('test_scrollkeeper.py'), meson.current_build_dir()],
	depends: test_programs,
	timeout: 60,
)
