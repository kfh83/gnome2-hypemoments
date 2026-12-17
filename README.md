# GNOME 2.10 for modern Linux systems

This repository builds the GNOME 2.10 desktop with Clang, Meson, and Ninja on modern Linux distributions. It uses the host system's libraries wherever available and integrates with D-Bus, UDisks2, Avahi, UPower, systemd-logind or elogind, libsecret, PulseAudio or PipeWire, libcanberra, and GStreamer 1.0.

Supported distributions include Debian, Devuan, Fedora, Arch, Artix, Void on glibc or musl, and Alpine. Supported init systems include systemd, sysvinit, runit, and OpenRC.

## Quick start

Build and install the full GNOME 2.10 desktop in one command:

```sh
./install.sh
```

To also install and enable GDM as your display manager:

```sh
./install.sh --enable-gdm
```

Useful options:

```sh
./install.sh --dry-run                           # Preview every step without changing the system
./install.sh --menu                              # Pick components interactively before building
./install.sh --list-presets                      # Show available presets
./install.sh --preset minimal                    # Build a smaller preset
./install.sh --prefix /opt/gnome-2.10            # Install into /opt/gnome-2.10 instead of /usr/local
./install.sh --no-deps                           # Skip distro package installation
./install.sh --build-only                        # Build without installing
./install.sh --help                              # Full list of options
```

`./install.sh` automatically detects your distribution and init system, installs dependencies (bootstrapping any missing legacy GTK 2/GNOME 2 base libraries), configures Meson (including musl thread-stack flags on musl systems), builds with `ninja`, installs into the prefix, registers shared libraries and X sessions, and optionally enables GDM.

If you include Mozilla, Yelp, or Epiphany, the build downloads and verifies the Mozilla 1.7.13 source tarball automatically during compilation using `manifests/mozilla-1.7.13.txt`.

The CPU frequency applet requires `/usr/local` or `/usr` because D-Bus and polkit read system service files only from standard system prefixes.

## Step-by-step / manual build

If you prefer to run each step by hand:

1. **Install dependencies:**

```sh
python3 tools/install_deps.py
```

2. **Configure the build** (interactively with `./configure`, from a preset with `./configure --preset minimal --setup`, or directly with Meson):

```sh
./configure --setup
# or directly:
meson setup build --native-file meson/clang.ini
```

On musl systems, pass `--native-file meson/clang-musl.ini` so binaries receive a 2 MiB default thread stack. If fallback libraries were bootstrapped into your prefix, pass `--pkg-config-path=/usr/local/lib/pkgconfig` as well.

Meson detects the host init system and GDM PAM layout automatically. To override them at configure time, pass `-Dinit_system=<systemd|sysvinit|runit|openrc|none>` and `-Dpam_distro=<debian|redhat|arch|void|alpine|generic>`.

3. **Build and test:**

```sh
ninja -C build
meson test -C build
```

4. **Install and register the desktop:**

```sh
sudo python3 tools/install_desktop.py -C build --enable-gdm
```

Omit `--enable-gdm` if you prefer to keep your existing display manager and choose the "GNOME 2.10" session from its login screen. Pass `--init <systemd|sysvinit|runit|openrc>` to override init system detection.

## Uninstalling

Remove an installed GNOME 2.10 desktop and its OS integration (works both with a build directory and on already-installed environments without one):

```sh
./uninstall.sh
```

Useful options:

```sh
./uninstall.sh --dry-run                         # Preview every removal without changing the system
./uninstall.sh --prefix /opt/gnome-2.10          # Uninstall from a custom prefix
./uninstall.sh --keep-gdm                        # Leave GDM service and PAM files untouched
./uninstall.sh --purge                           # Also remove the system 'gdm' user and group
./uninstall.sh -y                                # Skip confirmation prompt
```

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
