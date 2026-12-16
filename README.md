# GNOME 2.10 for modern Linux systems

This repository builds the GNOME 2.10 desktop with Clang, Meson, and Ninja on modern Linux distributions. It uses the host system's libraries wherever available and integrates with D-Bus, UDisks2, Avahi, UPower, systemd-logind or elogind, libsecret, PulseAudio or PipeWire, libcanberra, and GStreamer 1.0.

Supported distributions include Debian, Devuan, Fedora, Arch, Artix, Void on glibc or musl, and Alpine. Supported init systems include systemd, sysvinit, runit, and OpenRC.

## Install dependencies

Run the dependency installer from the repository root. It detects your distribution from `/etc/os-release`, installs the packages from the matching list under `docs/`, and builds any legacy GNOME 2 base libraries that the distribution does not package into your install prefix.

```sh
python3 tools/install_deps.py --dry-run
python3 tools/install_deps.py
```

The default install prefix is `/usr/local`. Pass `--prefix /opt/gnome-2.10` if you prefer an isolated prefix under `/opt`, `--distro <name>` to override distribution detection, or `--non-systemd` on non-systemd Arch derivatives such as Artix.

## Configure the build

Run `./configure --setup` to configure a full build of all 72 components. It selects `meson/clang.ini` on glibc systems or `meson/clang-musl.ini` on musl systems, passes any bootstrapped prefix `pkgconfig` directory, and saves your selections to `.config`.

```sh
./configure --setup
```

To pick components interactively in a menu, run `./configure` without arguments. To configure non-interactively from a preset, pass `--preset`:

```sh
./configure --list-presets
./configure --preset minimal --setup
./configure --preset desktop-web --prefix /opt/gnome-2.10 --setup
```

You can also run Meson directly:

```sh
meson setup build --native-file meson/clang.ini
```

On musl systems, pass `--native-file meson/clang-musl.ini` so binaries receive a 2 MiB default thread stack. If fallback libraries were bootstrapped into your prefix, pass `--pkg-config-path=/usr/local/lib/pkgconfig` as well.

Meson detects the host init system and GDM PAM layout automatically. To override them at configure time, pass `-Dinit_system=<systemd|sysvinit|runit|openrc|none>` and `-Dpam_distro=<debian|redhat|arch|void|alpine|generic>`.

## Build and test

Build with Ninja under a memory cap so parallel Clang jobs do not exhaust system memory. On systemd systems:

```sh
systemd-run --user --scope -p MemoryMax=3G -p MemorySwapMax=0 ninja -j4 -C build
```

On systems without systemd:

```sh
ninja -j4 -C build
```

If you include Mozilla, Yelp, or Epiphany, the build downloads and verifies the Mozilla 1.7.13 source tarball automatically during compilation using `manifests/mozilla-1.7.13.txt`.

To run the test suite for all enabled components or a single component:

```sh
meson test -C build
meson test -C build --suite gnome-vfs
```

## Install and start the desktop

Run the desktop installer to install the build, register shared libraries with the dynamic linker, link the X session entry for display managers, and optionally install and enable GDM:

```sh
python3 tools/install_desktop.py -C build --enable-gdm --dry-run
sudo python3 tools/install_desktop.py -C build --enable-gdm
```

Omit `--enable-gdm` if you prefer to keep your existing display manager and choose the "GNOME 2.10" session from its login screen. Pass `--init <systemd|sysvinit|runit|openrc>` to override init system detection.

The CPU frequency applet requires `/usr/local` or `/usr` because D-Bus and polkit read system service files only from standard system prefixes.

## Modern icon themes

GNOME 2.10 applications look up older icon names than modern icon themes ship. To generate a compatibility bridge for a modern theme such as Breeze, run the bridge tool and select the printed theme name in Theme Preferences:

```sh
gnome-icon-theme-bridge breeze
```

Run the command again after updating the source icon theme.

## Distribution guides

- [Debian 13 guide](docs/debian-13.md)
- [Cross-distribution guide](docs/cross-distro.md)
- Package lists under [docs/](docs/) for Debian, Devuan, Fedora, Arch, Void, and Alpine

## License

Each GNOME 2.10 component under `src/` keeps its upstream license, primarily GPL-2.0 and LGPL-2.1, as documented in its own `COPYING` file. Mozilla 1.7.13 is fetched at build time under its upstream MPL/GPL/LGPL tri-license.
