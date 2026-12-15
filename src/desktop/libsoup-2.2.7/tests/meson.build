foreach prog : [
	'auth-test',
	'date',
	'dict',
	'dns',
	'get',
	'getbug',
	'revserver',
	'simple-httpd',
	'simple-proxy',
	'test-loopback',
	'uri-parsing',
]
	exe = executable(prog,
		prog + '.c',
		include_directories: top_inc,
		link_with: libsoup,
		dependencies: soup_deps,
	)
	if prog in ['date', 'test-loopback', 'uri-parsing']
		test(prog, exe)
	endif
endforeach
