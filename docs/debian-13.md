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

To select specific components or start from a preset instead of building all 72 subprojects, run the interactive configuration tool:

```sh
./configure
```

Or configure non-interactively from a preset:

```sh
./configure --list-presets
./configure --preset minimal --prefix /opt/gnome-2.10 --setup
./configure --preset desktop --enable epiphany --setup
```

[!] Install the desktop into `/opt/gnome-2.10`:

```sh
sudo meson install -C build
```

[!] To install into `/usr/local` instead, set the prefix before the build, and let the linker find the new libraries after the install:

```sh
meson configure build -Dprefix=/usr/local
ninja -C build
sudo meson install -C build
sudo ldconfig
```

[!] Programs in `/usr/local/bin` run in place of Debian's programs with the same name.

[!] The CPU frequency applet changes the processor's speed only in `/usr` or `/usr/local`, because the system bus and polkit look for its service only there.

## [!] Try the panel in a window

[!] Xephyr shows a second X display in a window. Install it with:

```sh
sudo apt install xserver-xephyr
```

## [!] Log in to the desktop

[!] The login screen lists the installed desktop as "GNOME 2.10". Login screens don't look for sessions in `/opt`, so an installation there needs a link:

```sh
sudo mkdir -p /usr/local/share/xsessions
sudo ln -s /opt/gnome-2.10/share/xsessions/gnome-2.10.desktop /usr/local/share/xsessions/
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
| PWLib, OpenH323  | gnomemeeting                                                        |
| libcroco         | librsvg                                                             |
| libmusicbrainz 2 | gst-plugins                                                         |
| [!] Mozilla Gecko | [!] epiphany, librsvg and totem                                    |
| Python 2         | pygtk                                                               |
