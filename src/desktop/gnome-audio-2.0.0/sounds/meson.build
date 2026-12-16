install_data(
	'card_shuffle.wav',
	'email.wav',
	'error.wav',
	'generic.wav',
	'info.wav',
	'phone.wav',
	'question.wav',
	'shutdown1.wav',
	'startup3.wav',
	'warning.wav',
	install_dir: soundsdir,
)

install_data(
	'gtk-events/activate.wav',
	'gtk-events/clicked.wav',
	'gtk-events/toggled.wav',
	install_dir: soundsdir / 'gtk-events',
)

install_data(
	'panel/slide.wav',
	install_dir: soundsdir / 'panel',
)

install_symlink('login.wav',
	pointing_to: 'startup3.wav',
	install_dir: soundsdir,
)

install_symlink('logout.wav',
	pointing_to: 'shutdown1.wav',
	install_dir: soundsdir,
)
