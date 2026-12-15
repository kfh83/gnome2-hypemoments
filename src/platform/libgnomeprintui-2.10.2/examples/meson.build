foreach name : [
	'example_01',
	'example_02',
	'example_03',
	'example_04',
	'example_05',
	'example_06',
	'example_08',
	'example_09',
	'example_11',
	'example_12',
]
	executable(name,
		name + '.c',
		include_directories: [top_inc],
		link_with: libgnomeprintui,
		dependencies: gpui_deps,
	)
endforeach

executable('example_10',
	'example_10.c',
	include_directories: [top_inc],
	link_with: libgnomeprintui,
	dependencies: gpui_deps + [libglade_dep],
)
