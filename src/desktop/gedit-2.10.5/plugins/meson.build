plugindir = libdir / 'gedit-2/plugins'
plugin_gladedir = datadir / 'gedit-2/glade'
plugin_c_args = [
	'-DGNOME_ICONDIR="@0@"'.format(datadir / 'pixmaps'),
	'-DGEDIT_GLADEDIR="@0@"'.format(datadir / 'gedit-2/glade/'),
]

foreach p : ['changecase', 'docinfo', 'savecopy', 'sample', 'time', 'indent', 'taglist', 'shell_output', 'sort']
	subdir(p)
endforeach
if have_spell
	subdir('spell')
endif
