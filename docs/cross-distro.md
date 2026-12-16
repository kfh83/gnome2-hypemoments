# Building and installing on other Linux distributions

GNOME 2.10 builds with Clang and Meson on Debian, Devuan, Fedora, Arch, Void, and Alpine, across systemd, sysvinit, runit, and OpenRC.

## 1. Install build dependencies

Run the dependency installer from the repository root. It reads `/etc/os-release` and uses the matching package manifest under `docs/`.

```sh
python3 tools/install_deps.py --dry-run
python3 tools/install_deps.py
```

You can also pick a distribution explicitly:

```sh
python3 tools/install_deps.py --distro devuan
python3 tools/install_deps.py --distro fedora
python3 tools/install_deps.py --distro arch
python3 tools/install_deps.py --distro void
python3 tools/install_deps.py --distro alpine
```

## 2. Configure the build

On glibc distributions (Debian, Devuan, Fedora, Arch, and Void glibc):

```sh
meson setup build --native-file meson/clang.ini
```

On distributions shipping Clang 20 or newer (such as Fedora 42+ and rolling Void or Arch), pass `-Dwerror=false` so new compiler warnings do not stop the build:

```sh
meson setup build --native-file meson/clang.ini -Dwerror=false
```

On musl distributions (Void musl and Alpine), use the musl native file so binaries get a 2 MiB default thread stack instead of musl's 128 KiB default:

```sh
meson setup build --native-file meson/clang-musl.ini
```

Meson auto-detects both `init_system` (`systemd`, `sysvinit`, `runit`, `openrc`, or `none`) and `pam_distro` (`debian`, `redhat`, `arch`, `void`, `alpine`, or `generic`) for GDM. You can override either option at configure time:

```sh
meson setup build --native-file meson/clang.ini -Dinit_system=runit -Dpam_distro=debian
```

To select a smaller preset or toggle individual components, run `./configure` instead.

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

[arch-packages.txt](arch-packages.txt) covers all official repository dependencies. Arch moved four legacy GTK 2 libraries to the AUR, so install them with an AUR helper before running `meson setup`:

```sh
yay -S gtk2 libart-lgpl libgnomecanvas vte
```

On Artix Linux without systemd, pass `--non-systemd` to `tools/install_deps.py` so `systemd-libs` is skipped, and install `elogind` and `libelogind`.

### Void Linux (glibc and musl)

[void-packages.txt](void-packages.txt) provides all dependencies except GTK 2 `vte` (`0.28.2`), which is used only by `gnome-terminal`. Either build `vte 0.28.2` into your install prefix first, or disable `gnome-terminal`:

```sh
./configure --preset desktop --disable gnome-terminal --setup
```

Enable the `dbus` and `elogind` runit services under `/var/service` before starting GDM.

### Alpine Linux (musl and OpenRC)

[alpine-packages.txt](alpine-packages.txt) covers all packages available in Alpine's repositories. Alpine does not ship `libIDL` (`0.8.14`), `libgnomecanvas` (`2.30.3`), or GTK 2 `vte` (`0.28.2`), so build those three tarballs into your prefix first and configure with `--native-file meson/clang-musl.ini`.
