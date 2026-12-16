test_extractor = executable('test-extractor',
	['test-extractor.c', sj_marshal[1]],
	include_directories: [top_inc, src_inc],
	link_with: sj_lib,
	dependencies: sj_deps,
	c_args: sj_c_args,
)

test('extractor-gst1', test_extractor,
	env: {'SJ_TEST_SOURCE': 'audiotestsrc num-buffers=30 wave=sine freq=440 ! capsfilter caps=audio/x-raw,rate=44100,channels=2'},
	timeout: 30,
)
