libevolution_calendarprivate = static_library('evolution-calendarprivate',
	[
		'authentication.c',
	],
	shell_idl[0],
	include_directories: [
		top_inc, shell_inc,
		include_directories('..'),
		include_directories('../../widgets'),
		include_directories('../../a11y/calendar'),
	],
	c_args: [
		'-DG_LOG_DOMAIN="calendar-gui"',
		'-DEVOLUTION_DATADIR="' + datadir + '"',
		'-DEVOLUTION_GLADEDIR="' + gladedir + '"',
		'-DEVOLUTION_ETSPECDIR="' + etspecdir + '"',
		'-DEVOLUTION_IMAGESDIR="' + imagesdir + '"',
		'-DEVOLUTION_GALVIEWSDIR="' + viewsdir + '"',
		'-DEVOLUTION_UIDIR="' + evolutionuidir + '"',
		'-DPREFIX="' + prefix + '"',
	],
	dependencies: common_deps,
)
