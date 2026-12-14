engines = {
	'clearlooks': {'sources': files(
		'clearlooks/src/clearlooks_draw.c',
		'clearlooks/src/clearlooks_rc_style.c',
		'clearlooks/src/clearlooks_style.c',
		'clearlooks/src/clearlooks_theme_main.c',
		'clearlooks/src/support.c',
	)},
	'crux-engine': {
		'sources': files(
			'crux/src/crux-draw.c',
			'crux/src/crux-gradient.c',
			'crux/src/crux-main.c',
			'crux/src/crux-pixmaps.c',
			'crux/src/crux-rc-parser.c',
			'crux/src/crux-rc-style.c',
			'crux/src/crux-style.c',
			'crux/src/debug.c',
		),
		'c_args': ['-DDATADIR="' + theme_dir / 'Crux/pixmaps' + '"'],
	},
	'hcengine': {'sources': files(
		'hc/src/hc-main.c',
		'hc/src/hc-rc-style.c',
		'hc/src/hc-style.c',
	)},
	'industrial': {'sources': files(
		'industrial/src/industrial_rc_style.c',
		'industrial/src/industrial_style.c',
		'industrial/src/industrial_theme_main.c',
	)},
	'lighthouseblue': {'sources': files(
		'lighthouseblue/src/lighthouseblue_rc_style.c',
		'lighthouseblue/src/lighthouseblue_style.c',
		'lighthouseblue/src/lighthouseblue_theme_main.c',
	)},
	'metal': {'sources': files(
		'metal/src/metal_gtk2_drawing.c',
		'metal/src/metal_gtk2_engine.c',
		'metal/src/metal_gtk2_misc.c',
	)},
	'mist': {'sources': files(
		'mist/src/mist-rc-style.c',
		'mist/src/mist-style.c',
		'mist/src/mist.c',
	)},
	'redmond95': {'sources': files(
		'redmond/src/redmond_gtk2_drawing.c',
		'redmond/src/redmond_gtk2_engine.c',
		'redmond/src/redmond_gtk2_misc.c',
	)},
	'smooth': {
		'sources': files(
			'smooth/src/engine/shared/gtk/smooth_gtk_drawing.c',
			'smooth/src/engine/shared/gtk/smooth_gtk_misc.c',
			'smooth/src/engine/shared/gtk/smooth_gtk_rc.c',
			'smooth/src/engine/smooth_gtk2_drawing.c',
			'smooth/src/engine/smooth_gtk2_engine.c',
			'smooth/src/engine/smooth_gtk2_misc.c',
			'smooth/src/engine/smooth_gtk2_rc.c',
			'smooth/src/interfaces/abstract/abstract_drawing_interface.c',
			'smooth/src/interfaces/drawing_interface.c',
			'smooth/src/interfaces/gdk2/gdk2_drawing_interface.c',
			'smooth/src/interfaces/shared/gdk/gdk_drawing_interface.c',
			'smooth/src/utils/calc_colors.c',
			'smooth/src/utils/draw_arrows.c',
			'smooth/src/utils/draw_border.c',
			'smooth/src/utils/draw_checkmark.c',
			'smooth/src/utils/draw_fill.c',
			'smooth/src/utils/draw_grips.c',
		),
		'c_args': [
			'-DINTERFACE_DEFINES=<interfaces/gdk2/gdk2_type_defines.h>',
			'-DENGINE_HEADER=<engine/smooth_gtk2_engine.h>',
			'-DENGINE_RC_HEADER=<engine/smooth_gtk2_rc.h>',
			'-DENGINE_MISC_HEADER=<engine/smooth_gtk2_misc.h>',
		],
		'include_directories': 'smooth/src',
	},
	'thinice': {'sources': files(
		'thinice/src/thinice_main.c',
		'thinice/src/thinice_rc_style.c',
		'thinice/src/thinice_theme_draw.c',
	)},
}

skip_option = files('skip-option.c')

engine_modules = []
foreach name, engine : engines
	engine_modules += shared_module(name,
		engine['sources'],
		skip_option,
		c_args: engine.get('c_args', []),
		include_directories: ['.', engine.get('include_directories', [])],
		dependencies: [gtk_dep, cc.find_library('m')],
		gnu_symbol_visibility: 'hidden',
		install: true,
		install_dir: engine_dir,
	)
endforeach
