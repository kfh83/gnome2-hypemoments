# Building on Debian 13

Install the build dependencies from the repository root:

```sh
grep -v '^#' docs/debian-13-packages.txt | xargs sudo apt-get install --no-install-recommends
```

Then download, verify and extract the upstream sources. A git checkout already has the trees under `src/`, and the script leaves existing trees alone.

```sh
python3 tools/fetch_sources.py
```

## [!] Build and test

[!] Build everything with Clang, then run the tests:

```sh
meson setup build --native-file meson/clang.ini
ninja -C build
meson test -C build
```

[!] Install the desktop into `/opt/gnome-2.10`:

```sh
sudo meson install -C build
```

## [!] Modern icon themes

[!] GNOME 2.10 programs ask for other icon names than modern themes have. Make a modern theme such as Breeze usable for them with this command. It prints the name of the icon theme to choose:

```sh
/opt/gnome-2.10/bin/gnome-icon-theme-bridge breeze
```

[!] Run it again after an update of the theme.

## [!] System libraries

[!] The desktop uses Debian's own GLib, GTK 2, libxml2, libpng and other libraries wherever Debian 13 has them. Only the components Debian lacks are built from `src/`.

## Dependencies Debian 13 does not have

GNOME 2.10 components refer to these libraries, and Debian 13 has no development package for them.

| Library          | Referred to by                                                      |
|------------------|---------------------------------------------------------------------|
| [!] HAL          | [!] gnome-utils, gnome-volume-manager and nautilus-cd-burner        |
| [!] Howl         | [!] gnome-games and gnomemeeting                                    |
| libgnomecups     | libgnomeprint                                                       |
| PWLib, OpenH323  | gnomemeeting                                                        |
| libcroco         | librsvg                                                             |
| libmusicbrainz 2 | gst-plugins                                                         |
| Mozilla Gecko    | epiphany, librsvg, totem and yelp                                   |
| Python 2         | pygtk                                                               |
