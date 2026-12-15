test_progs = [
	'test-completion',
	'test-table-1',
	'test-text',
	'test-tree-1',
	'test-tree-3',
	'test-shortcut-bar',
	'test-define-views',
]

foreach prog : test_progs
	executable(prog,
		prog + '.c',
		e_marshal_h,
		include_directories: gal_inc,
		link_with: [libgal, libgal_a11y],
		dependencies: gal_deps,
		c_args: [
			'-DETABLE_GLADEDIR="@0@"'.format(gladedir),
			'-DG_LOG_DOMAIN="e-table"',
		],
	)
endforeach

test_glade_files = [
	'../gal/e-table/e-table-config.glade',
	'../gal/e-table/e-table-config-no-group.glade',
	'../gal/e-table/e-table-field-chooser.glade',
	'../gal/menus/gal-define-views.glade',
	'../gal/menus/gal-view-instance-save-as-dialog.glade',
	'../gal/menus/gal-view-new-dialog.glade',
	'../gal/widgets/e-categories-master-list-dialog.glade',
	'../gal/widgets/gal-categories.glade',
]

foreach glade_file : test_glade_files
	configure_file(
		input: glade_file,
		output: '@PLAINNAME@',
		copy: true,
	)
endforeach

test_gal = executable('test-gal',
	'test-gal.c',
	e_marshal_h,
	include_directories: gal_inc,
	link_with: [libgal, libgal_a11y],
	dependencies: gal_deps,
)

with_display = find_program('with-display')
in_folder = find_program('in-folder')

libbonoboui_dep = dependency('libbonoboui-2.0', required: false)

test_env = environment({
	'LC_ALL': 'C.UTF-8',
	'TZ': 'UTC',
	'GAL_GLADEDIR': meson.current_build_dir(),
	'GAL_IMAGESDIR': meson.project_source_root() / 'art',
	'DBUS_SYSTEM_BUS_ADDRESS': 'unix:path=/nonexistent',
	'GNOME_ACCESSIBILITY': '0',
})
test_env.set('LIBGLADE_MODULE_PATH',
	libgnomeui_dep.get_variable('glade_modules', default_value: ''),
	libbonoboui_dep.found() ? libbonoboui_dep.get_variable('glade_modules', default_value: '') : '',
	'/usr/lib/x86_64-linux-gnu/libglade/2.0',
)

test('test-gal',
	with_display,
	args: [in_folder, test_gal],
	env: test_env,
)
