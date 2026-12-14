orb_sources = files(
	'GIOP/giop-connection.c',
	'GIOP/giop-endian.c',
	'GIOP/giop-recv-buffer.c',
	'GIOP/giop-send-buffer.c',
	'GIOP/giop-server.c',
	'GIOP/giop.c',
	'dynamic/dynany.c',
	'orb-core/allocators.c',
	'orb-core/corba-any.c',
	'orb-core/corba-context.c',
	'orb-core/corba-env.c',
	'orb-core/corba-loc.c',
	'orb-core/corba-nvlist.c',
	'orb-core/corba-object.c',
	'orb-core/corba-orb.c',
	'orb-core/corba-policy.c',
	'orb-core/corba-request.c',
	'orb-core/corba-string.c',
	'orb-core/corba-typecode.c',
	'orb-core/corba-types.c',
	'orb-core/iop-profiles.c',
	'orb-core/orbit-object.c',
	'orb-core/orbit-policy.c',
	'orb-core/orbit-small.c',
	'orb-core/orbit-trace.c',
	'orb-core/orbit-typelib.c',
	'orbit-init.c',
	'poa/orbit-adaptor.c',
	'poa/poa-manager.c',
	'poa/poa-policy.c',
	'poa/poa-servants.c',
	'poa/poa.c',
	'util/genrand.c',
	'util/orbit-options.c',
	'util/orbit-util.c',
)
if get_option('http')
	orb_sources += files('orb-core/orbhttp.c')
endif

foreach idl : ['orb-core/corba-defs', 'orb-core/iop-defs', 'poa/poa-defs', 'dynamic/dynamic-defs']
	orb_sources += custom_target(
		input: idl + '.idl',
		output: '@BASENAME@-common.c',
		command: orb_common_command + ['-D_PRE_3_0_COMPILER_'],
		depend_files: orb_idl_sources,
	)
endforeach

orb_sources += custom_target(
	input: 'orb-core/orbit-interface.idl',
	output: 'orbit-interface-common.c',
	command: orbit_idl_command + ['@INPUT@', '@OUTPUT@', '--', '--nostubs', '--noskels', '--noheaders'],
)

# The operation names start with Z in the IDL because identifiers there cannot start with an underscore.
orb_sources += custom_target(
	input: 'orb-core/corba-ops.idl',
	output: ['corba-ops.h', 'corba-ops-common.c', 'corba-ops-skels.c', 'corba-ops-stubs.c'],
	command: orbit_idl_command + [
		'--rename', 'ZZZis_a=_is_a', '--rename', 'ZZis_a=is_a', '--rename-skels', 'Z=_', '@INPUT@', '@OUTPUT@', '--',
	],
)

orb_inc = include_directories('.', 'orb-core', 'poa', 'GIOP', '../../include/orbit/orb-core')
liborbit = library('ORBit-2', orb_sources, orbit_headers,
	c_args: [
		'-DORBIT_VERSION="@0@"'.format(meson.project_version()),
		'-DORBIT_TYPELIB_DIR="@0@"'.format(typelib_dir),
		'-DORBIT_SYSTEM_RCFILE="@0@"'.format(sysconfdir / 'orbitrc'),
	],
	include_directories: [root_inc, orbit_inc, orb_inc],
	link_whole: linc,
	dependencies: [glib_dep, popt_dep, m_dep, socket_deps],
	version: '0.0.0',
	install: true,
	install_rpath: install_rpath,
)

# Uses the ORB from within this package, where the linc headers are available.
orbit_dep = declare_dependency(
	sources: orbit_headers,
	include_directories: [root_inc, orbit_inc],
	link_with: liborbit,
	dependencies: [glib_dep, m_dep],
)
meson.override_dependency('ORBit-2.0', declare_dependency(
	sources: orbit_headers,
	include_directories: include_directories('../../include'),
	compile_args: '-DORBIT2=1',
	link_with: liborbit,
	dependencies: [glib_dep, m_dep],
	version: meson.project_version(),
	variables: {'orbit_idl': orbit_idl.full_path()},
))
