composer_inc = include_directories('.')

composer_idl = custom_target('Composer-idl',
	input: 'Composer.idl',
	depend_files: ['Evolution-Composer.idl'],
	output: [
		'Composer.h',
		'Composer-common.c',
		'Composer-skels.c',
		'Composer-stubs.c',
	],
	command: [
		orbit_idl,
		'-I', meson.current_source_dir(),
		idl_includes,
		'--output-dir=@OUTDIR@',
		'@INPUT@',
	],
)

evo_composer_idl = custom_target('Evolution-Composer-idl',
	input: 'Evolution-Composer.idl',
	output: [
		'Evolution-Composer.h',
		'Evolution-Composer-common.c',
		'Evolution-Composer-skels.c',
		'Evolution-Composer-stubs.c',
	],
	command: [
		orbit_idl,
		'-I', meson.current_source_dir(),
		idl_includes,
		'--output-dir=@OUTDIR@',
		'@INPUT@',
	],
)

html_editor_idl = custom_target('Editor-idl',
	input: gtkhtml_idldir / 'Editor.idl',
	output: [
		'Editor.h',
		'Editor-common.c',
		'Editor-skels.c',
		'Editor-stubs.c',
	],
	command: [
		orbit_idl,
		'-I', meson.current_source_dir(),
		'-I', gtkhtml_idldir,
		idl_includes,
		'--output-dir=@OUTDIR@',
		'@INPUT@',
	],
)

libcomposer = static_library('composer',
	[
		'e-msg-composer-attachment-bar.c',
		'e-msg-composer-attachment.c',
		'e-msg-composer-hdrs.c',
		'e-msg-composer-select-file.c',
		'e-msg-composer.c',
		'evolution-composer.c',
		'listener.c',
	],
	composer_idl,
	html_editor_idl,
	shell_idl[0],
	include_directories: [
		top_inc,
		include_directories('../widgets'),
		widgets_misc_inc,
		shell_inc,
	],
	c_args: [
		'-DEVOLUTION_DATADIR="' + datadir + '"',
		'-DEVOLUTION_IMAGESDIR="' + imagesdir + '"',
		'-DEVOLUTION_UIDIR="' + evolutionuidir + '"',
		'-DEVOLUTION_GLADEDIR="' + gladedir + '"',
		'-DPREFIX="' + prefix + '"',
		'-DG_LOG_DOMAIN="composer"',
	],
	dependencies: common_deps,
)

install_data('Evolution-Composer.idl', 'Composer.idl', install_dir: idldir)
install_data('mail-composer-errors.xml', install_dir: errordir)
install_data('e-msg-composer-attachment.glade', install_dir: gladedir)
