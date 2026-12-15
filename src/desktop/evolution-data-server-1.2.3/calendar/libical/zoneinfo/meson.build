zoneinfo_dir = privdatadir / 'zoneinfo'

install_data('zones.tab', install_dir: zoneinfo_dir)

foreach region : [
  'Africa',
  'America',
  'Antarctica',
  'Arctic',
  'Asia',
  'Atlantic',
  'Australia',
  'Europe',
  'Indian',
  'Pacific',
]
  install_subdir(region, install_dir: zoneinfo_dir)
endforeach
