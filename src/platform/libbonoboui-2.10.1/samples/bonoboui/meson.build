executable('bonobo-hello', 'hello.c',
	c_args: '-DHELLO_SRCDIR="@0@/"'.format(meson.current_source_dir()),
	dependencies: bonoboui_dep,
)
install_data('Bonobo_Sample_Hello.xml', install_dir: uidir)
