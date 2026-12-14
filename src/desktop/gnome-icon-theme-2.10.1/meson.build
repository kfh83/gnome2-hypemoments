project('gnome-icon-theme', 'c',
	version: '2.10.1',
	meson_version: '>= 1.6.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'warning_level=2', 'werror=true'],
)

fs = import('fs')
i18n = import('i18n')
python = import('python').find_installation()

prefix = get_option('prefix')
libdir = prefix / get_option('libdir')
icon_dir = prefix / get_option('datadir') / 'icons'

folders = {
	'12x12': ['emblems', 'filesystems'],
	'16x16': ['apps', 'devices', 'filesystems', 'mimetypes', 'stock/chart', 'stock/code', 'stock/data', 'stock/document',
		'stock/emoticons', 'stock/form', 'stock/generic', 'stock/image', 'stock/io', 'stock/media', 'stock/navigation',
		'stock/net', 'stock/object', 'stock/table', 'stock/text'],
	'24x24': ['apps', 'devices', 'emblems', 'filesystems', 'mimetypes', 'stock/chart', 'stock/code', 'stock/data',
		'stock/document', 'stock/form', 'stock/generic', 'stock/image', 'stock/io', 'stock/media', 'stock/navigation',
		'stock/net', 'stock/object', 'stock/table', 'stock/text'],
	'32x32': ['apps', 'devices', 'filesystems', 'mimetypes', 'stock/chart', 'stock/code', 'stock/data', 'stock/document',
		'stock/generic', 'stock/io', 'stock/media', 'stock/net', 'stock/object'],
	'36x36': ['apps', 'emblems', 'filesystems', 'stock/document', 'stock/generic'],
	'48x48': ['apps', 'devices', 'emblems', 'filesystems', 'mimetypes', 'stock/code', 'stock/data', 'stock/document',
		'stock/generic', 'stock/io', 'stock/net'],
	'72x72': ['apps', 'filesystems'],
	'96x96': ['apps', 'filesystems'],
	'192x192': ['apps', 'devices', 'filesystems'],
	'scalable': ['emblems', 'filesystems'],
}

# GTK looks only into the folders that the index of a theme names. The system's hicolor theme, where programs find their
# icons under every theme, doesn't name these.
gnome_categories = ['devices', 'emblems', 'filesystems', 'mimetypes', 'stock/document', 'stock/emoticons', 'stock/generic']

# Emblems whose name is shown to the user
emblems = {
	'48x48/emblems': ['OK', 'art', 'bin', 'camera', 'certified', 'cool', 'cvs-added', 'cvs-conflict', 'cvs-controlled',
		'cvs-modified', 'cvs-new-file', 'cvs-removed', 'cvs-sticky-tag', 'danger', 'desktop', 'distinguished', 'documents',
		'draft', 'generic', 'handshake', 'important', 'marketing', 'money', 'multimedia', 'new', 'noread', 'note', 'nowrite',
		'ohno', 'package', 'people', 'personal', 'pictures', 'plan', 'presentation', 'sales', 'shared', 'sound',
		'symbolic-link', 'special', 'trash', 'urgent', 'web'],
	'scalable/emblems': ['favorite', 'mail'],
}

installed_folders = []
foreach size, categories : folders
	foreach category : categories
		folder = size / category
		theme = category in gnome_categories ? 'gnome' : 'hicolor'
		templates = []
		foreach name : emblems.get(folder, [])
			templates += 'emblem-' + name + '.icon.in'
			i18n.merge_file(
				input: folder / 'emblem-' + name + '.icon.in',
				output: 'emblem-' + name + '.icon',
				type: 'desktop',
				args: '--keyword=DisplayName',
				po_dir: 'po',
				install: true,
				install_dir: icon_dir / theme / folder,
			)
		endforeach
		install_subdir(folder,
			install_dir: icon_dir / theme / folder,
			strip_directory: true,
			exclude_files: templates,
		)
		installed_folders += theme / folder
	endforeach
endforeach

index = i18n.merge_file(
	input: 'index.theme.in',
	output: 'index.theme',
	type: 'desktop',
	po_dir: 'po',
	install: true,
	install_dir: icon_dir / 'gnome',
)

# Older names of some icons
foreach name, target : {
	'application-qif': 'application-x-qw',
	'application-x-backup': 'application-x-trash',
	'application-x-core-file': 'application-x-core',
	'application-x-gnome-app-info': 'application-x-desktop',
	'application-x-java-byte-code': 'application-x-class-file',
	'application-x-object-file': 'application-x-object',
	'application-x-smil': 'application-smil',
	'audio-x-midi': 'audio-midi',
	'image-svg': 'image-svg+xml',
	'text-x-c': 'text-x-csrc',
	'text-x-c++': 'text-x-c++src',
	'text-x-c-header': 'text-x-chdr',
	'text-x-sh': 'application-x-shellscript',
}
	install_symlink('gnome-mime-' + name + '.png',
		pointing_to: 'gnome-mime-' + target + '.png',
		install_dir: icon_dir / 'gnome/48x48/mimetypes',
	)
endforeach
foreach size : ['16x16', '24x24']
	foreach name, target : {
		'filesystems/gnome-fs-locally-shared': '../stock/net/stock_shared-by-me',
		'filesystems/gnome-fs-share-private': '../stock/net/stock_shared-to-me',
		'stock/io/stock_save_as': 'stock_save-as',
	}
		install_symlink(name.split('/')[-1] + '.png',
			pointing_to: target + '.png',
			install_dir: icon_dir / 'hicolor' / size / fs.parent(name),
		)
	endforeach
endforeach

theme_folders = installed_folders

# The modern names of the icons. Reading the table makes a change to it set up the build again.
icon_names = files('icon-names.txt')
modern_links = files('modern_links.py')
fs.read(icon_names[0])
foreach line : run_command(python, modern_links, icon_names, 'gnome', meson.current_source_dir(), theme_folders, check: true).stdout().strip().splitlines()
	link = line.split()
	install_symlink(link[1], pointing_to: link[2], install_dir: icon_dir / link[0])
	if link[0] not in installed_folders
		installed_folders += link[0]
	endif
endforeach

# Other icon themes give their icons the modern names with these.
shared_dir = prefix / get_option('datadir') / 'gnome-icon-theme'
install_data('icon-names.txt', 'modern_links.py', install_dir: shared_dir)

configure_file(
	input: 'gnome-icon-theme.pc.in',
	output: 'gnome-icon-theme.pc',
	configuration: {
		'prefix': prefix,
		'exec_prefix': prefix,
		'libdir': libdir,
		'shared_dir': shared_dir,
		'includedir': prefix / get_option('includedir'),
		'VERSION': meson.project_version(),
	},
	install: true,
	install_dir: libdir / 'pkgconfig',
)
# Configure checks of other components ask for it by name.
meson.override_dependency('gnome-icon-theme', declare_dependency(
	version: meson.project_version(),
	variables: {
		'icon_names': meson.current_source_dir() / 'icon-names.txt',
		'modern_links': meson.current_source_dir() / 'modern_links.py',
	},
))

subdir('bridge')
subdir('tests')
