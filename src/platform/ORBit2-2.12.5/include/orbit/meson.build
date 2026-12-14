orbit_includedir = includedir / 'orbit-2.0'

orbit_config = configuration_data({
	'ORBIT_SERIAL': orbit_serial,
	'ORBIT_MAJOR_VERSION': versions[0],
	'ORBIT_MINOR_VERSION': versions[1],
	'ORBIT_MICRO_VERSION': versions[2],
})

corba_types = '''
#include "@0@/util/basic_types.h"
typedef struct {char s1;} CORBA_struct;
typedef void *CORBA_pointer;
'''.format(meson.current_source_dir())
foreach type : [
	'octet', 'boolean', 'char', 'wchar', 'short', 'long', 'long_long', 'float', 'double', 'long_double', 'struct',
	'pointer',
]
	orbit_config.set(
		'ORBIT_ALIGNOF_CORBA_' + type.to_upper(),
		cc.alignment('CORBA_' + type, prefix: corba_types, dependencies: glib_dep),
	)
endforeach
configure_file(
	input: 'orbit-config.h.in',
	output: 'orbit-config.h',
	configuration: orbit_config,
	install_dir: orbit_includedir / 'orbit',
)

install_headers('orbit.h', 'orbit-types.h', install_dir: orbit_includedir / 'orbit')
install_headers(
	'util/basic_types.h',
	'util/orbit-genrand.h',
	'util/orbit-util.h',
	install_dir: orbit_includedir / 'orbit/util',
)
