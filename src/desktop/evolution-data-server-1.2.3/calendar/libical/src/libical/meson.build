libical_inc = include_directories('.')

icalversion_conf = configuration_data()
icalversion_conf.set('PACKAGE', 'libical')
icalversion_conf.set('VERSION', '0.24')

icalversion_h = configure_file(
  input: 'icalversion.h.in',
  output: 'icalversion.h',
  configuration: icalversion_conf,
)

icalderivedparameter_h = custom_target('icalderivedparameter.h',
  input: ['icalderivedparameter.h.in', libical_design_dir / 'parameters.csv'],
  output: 'icalderivedparameter.h',
  command: [perl, '-I', libical_scripts_dir, libical_scripts_dir / 'mkderivedparameters.pl', '-i', '@INPUT0@', '-h', '@INPUT1@'],
  capture: true,
  install: true,
  install_dir: privincludedir / 'libical',
)

icalderivedproperty_h = custom_target('icalderivedproperty.h',
  input: ['icalderivedproperty.h.in', libical_design_dir / 'properties.csv', libical_design_dir / 'value-types.csv'],
  output: 'icalderivedproperty.h',
  command: [perl, '-I', libical_scripts_dir, libical_scripts_dir / 'mkderivedproperties.pl', '-i', '@INPUT0@', '-h', '@INPUT1@', '@INPUT2@'],
  capture: true,
  install: true,
  install_dir: privincludedir / 'libical',
)

icalderivedvalue_h = custom_target('icalderivedvalue.h',
  input: ['icalderivedvalue.h.in', libical_design_dir / 'value-types.csv'],
  output: 'icalderivedvalue.h',
  command: [perl, '-I', libical_scripts_dir, libical_scripts_dir / 'mkderivedvalues.pl', '-i', '@INPUT0@', '-h', '@INPUT1@'],
  capture: true,
  install: true,
  install_dir: privincludedir / 'libical',
)

icalderivedparameter_c = custom_target('icalderivedparameter.c',
  input: ['icalderivedparameter.c.in', libical_design_dir / 'parameters.csv'],
  output: 'icalderivedparameter.c',
  command: [perl, '-I', libical_scripts_dir, libical_scripts_dir / 'mkderivedparameters.pl', '-i', '@INPUT0@', '-c', '@INPUT1@'],
  capture: true,
)

icalderivedproperty_c = custom_target('icalderivedproperty.c',
  input: ['icalderivedproperty.c.in', libical_design_dir / 'properties.csv', libical_design_dir / 'value-types.csv'],
  output: 'icalderivedproperty.c',
  command: [perl, '-I', libical_scripts_dir, libical_scripts_dir / 'mkderivedproperties.pl', '-i', '@INPUT0@', '-c', '@INPUT1@', '@INPUT2@'],
  capture: true,
)

icalderivedvalue_c = custom_target('icalderivedvalue.c',
  input: ['icalderivedvalue.c.in', libical_design_dir / 'value-types.csv'],
  output: 'icalderivedvalue.c',
  command: [perl, '-I', libical_scripts_dir, libical_scripts_dir / 'mkderivedvalues.pl', '-i', '@INPUT0@', '-c', '@INPUT1@'],
  capture: true,
)

icalrestriction_c = custom_target('icalrestriction.c',
  input: ['icalrestriction.c.in', libical_design_dir / 'restrictions.csv'],
  output: 'icalrestriction.c',
  command: [perl, libical_scripts_dir / 'mkrestrictiontable.pl', '-i', '@INPUT0@', '@INPUT1@'],
  capture: true,
)

libical_gen_headers = [
  icalversion_h,
  icalderivedparameter_h,
  icalderivedproperty_h,
  icalderivedvalue_h,
]

install_headers(
  'ical.h',
  'icalarray.h',
  'icalattach.h',
  'icalcomponent.h',
  'icalduration.h',
  'icalenums.h',
  'icalerror.h',
  'icallangbind.h',
  'icalmemory.h',
  'icalmime.h',
  'icalparameter.h',
  'icalparser.h',
  'icalperiod.h',
  'icalproperty.h',
  'icalrecur.h',
  'icalrestriction.h',
  'icaltime.h',
  'icaltimezone.h',
  'icaltypes.h',
  'icalvalue.h',
  'pvl.h',
  'sspm.h',
  install_dir: privincludedir / 'libical',
)

libical_evolution = static_library('ical-evolution',
  libical_gen_headers,
  icalderivedparameter_c,
  icalderivedproperty_c,
  icalderivedvalue_c,
  icalrestriction_c,
  'icalarray.c',
  'icalattach.c',
  'icalcomponent.c',
  'icalenums.c',
  'icalerror.c',
  'icalmemory.c',
  'icalmime.c',
  'icalparameter.c',
  'icalparser.c',
  'icalproperty.c',
  'icalrecur.c',
  'icaltime.c',
  'icaltimezone.c',
  'icalduration.c',
  'icalperiod.c',
  'icaltypes.c',
  'icalvalue.c',
  'pvl.c',
  'sspm.c',
  'vsnprintf.c',
  'icallangbind.c',
  'caldate.c',
  include_directories: [libical_top_inc, libical_src_inc, libical_inc],
  c_args: [
    '-DPACKAGE_DATA_DIR="@0@"'.format(privdatadir),
    '-D_REENTRANT',
  ],
  dependencies: [threads_dep],
  pic: true,
)
