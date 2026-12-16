# Building and installing on other Linux distributions

GNOME 2.10 builds with Clang and Meson on Debian, Devuan, Fedora, Arch, Artix, Void (glibc and musl), and Alpine, across systemd, sysvinit, runit, and OpenRC. Every distribution uses the same three-step workflow from the repository root, with no manual AUR installs or manual tarball builds required.

## 1. Install build dependencies

Run the dependency installer from the repository root. It reads `/etc/os-release`, installs the distribution's packages from the matching manifest under `docs/`, and runs [bootstrap_deps.py](../tools/bootstrap_deps.py) to build any legacy GNOME 2 base libraries the distribution does not ship into your install prefix (default `/opt/gnome-2.10`):

```sh
python3 tools/install_deps.py --dry-run
python3 tools/install_deps.py
```

Pass `--prefix /usr/local` if you plan to install into `/usr/local`, or `--distro <name>` to override auto-detection (`debian`, `devuan`, `fedora`, `arch`, `void`, or `alpine`). On Debian, Devuan, and Fedora, every base library is already in the system repositories and nothing extra is bootstrapped.

## 2. Configure the build

Run `./configure --setup` to configure the build directory. It auto-detects musl (`meson/clang-musl.ini`) versus glibc (`meson/clang.ini`), adds bootstrapped prefix `pkgconfig` directories when present, and bootstraps any missing fallback library automatically if step 1 was skipped:

```sh
./configure --setup
```

To select a smaller preset or toggle individual components interactively, run `./configure` without `--setup`.

You can also invoke Meson directly. On glibc distributions (Debian, Devuan, Fedora, Arch, and Void glibc):

```sh
meson setup build --native-file meson/clang.ini
```

On musl distributions (Void musl and Alpine), use the musl native file so binaries get a 2 MiB default thread stack instead of musl's 128 KiB default, and pass `--pkg-config-path=/opt/gnome-2.10/lib/pkgconfig` when fallback libraries were bootstrapped into the prefix:

```sh
meson setup build --native-file meson/clang-musl.ini --pkg-config-path=/opt/gnome-2.10/lib/pkgconfig
```

Meson auto-detects both `init_system` (`systemd`, `sysvinit`, `runit`, `openrc`, or `none`) and `pam_distro` (`debian`, `redhat`, `arch`, `void`, `alpine`, or `generic`) for GDM. You can override either option at configure time:

```sh
meson setup build --native-file meson/clang.ini -Dinit_system=runit -Dpam_distro=debian
```

## 3. Build and install

Build under a memory cap so parallel Clang jobs cannot exhaust RAM:

```sh
ninja -j4 -C build
```

Then install and integrate the desktop with the host linker, X sessions, and display manager:

```sh
python3 tools/install_desktop.py -C build --enable-gdm --dry-run
sudo python3 tools/install_desktop.py -C build --enable-gdm
```

Pass `--init sysvinit`, `--init runit`, `--init openrc`, or `--init systemd` if you want to override host init detection.

## Distribution notes

### Devuan (sysvinit, runit, or OpenRC)

[devuan-packages.txt](devuan-packages.txt) replaces `libsystemd-dev` with `libelogind-dev`, `elogind`, and `dbus-x11`. All other dependencies match Debian 13. GDM's `Xsession` script starts a session D-Bus with `dbus-run-session` automatically when systemd is absent, and `gnome-session` talks to `elogind` over `org.freedesktop.login1` for shutdown and restart.

### Fedora

[fedora-packages.txt](fedora-packages.txt) includes every required library from Fedora's official repositories, including `gtk2-devel`, `libIDL-devel`, `libart_lgpl-devel`, `libgnomecanvas-devel`, and `vte-devel`. GDM automatically selects its `redhat` PAM stack (`password-auth`).

### Arch Linux and Artix

[arch-packages.txt](arch-packages.txt) covers all official repository dependencies. Arch moved `gtk2`, `libart-lgpl`, `libgnomecanvas`, and `vte` out of its official repositories, so `tools/install_deps.py` and `./configure --setup` automatically build them from verified GNOME tarballs into your prefix (or use them from the system if you already installed them from the AUR).

On Artix Linux without systemd, pass `--non-systemd` to `tools/install_deps.py` so `systemd-libs` is skipped, and install `elogind` and `libelogind`.

### Void Linux (glibc and musl)

[void-packages.txt](void-packages.txt) installs all dependencies available in Void's repositories (automatically dropping `glibc-locales` on musl hosts). Void does not package GTK 2 `vte` (`0.28.2`), so `tools/install_deps.py` and `./configure --setup` build `vte` into your prefix automatically. Enable the `dbus` and `elogind` runit services under `/var/service` before starting GDM.

### Alpine Linux (musl and OpenRC)

[alpine-packages.txt](alpine-packages.txt) installs all packages available in Alpine's repositories. Alpine does not package `libIDL` (`0.8.14`), `libgnomecanvas` (`2.30.3`), or GTK 2 `vte` (`0.28.2`), so `tools/install_deps.py` and `./configure --setup` build those three libraries into your prefix automatically using `meson/clang-musl.ini`.
