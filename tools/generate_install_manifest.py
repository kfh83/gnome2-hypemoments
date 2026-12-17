#!/usr/bin/env python3
"""Generate manifests/installed-paths.txt from a configured full Meson build directory.

The manifest records every file and GNOME-owned runtime directory that a full
GNOME 2.10 installation places under its prefix, with the build's libdir
normalized to the `{libdir}` placeholder so uninstall works on any distro
(multiarch Debian, lib64 Fedora, lib Arch/Void/Alpine) even when no build
directory or install log is present.
"""

from __future__ import annotations

import argparse
import json
import os
import subprocess
from pathlib import Path

# Non-empty files/dirs created by install scripts rather than Meson install_data/targets.
EXTRA_FILES = [
    "bin/mozilla",
    "bin/mozilla-config",
    "etc/bonobo-activation/bonobo-activation-config.xml",
    "etc/init.d/gdm",
    "etc/pam.d/gdm",
    "etc/pam.d/gdm-autologin",
    "etc/sv/gdm/finish",
    "etc/sv/gdm/run",
    "lib/systemd/system/gdm.service",
    "{libdir}/pkgconfig/mozilla-gtkmozembed.pc",
    "{libdir}/pkgconfig/mozilla-js.pc",
    "{libdir}/pkgconfig/mozilla-plugin.pc",
    "{libdir}/pkgconfig/mozilla-xpcom.pc",
    "share/gnome-2.10/installed-files.txt",
    "share/icons/Crux/icon-theme.cache",
    "share/icons/Flat-Blue/icon-theme.cache",
    "share/icons/HighContrast/icon-theme.cache",
    "share/icons/HighContrastInverse/icon-theme.cache",
    "share/icons/HighContrastLargePrint/icon-theme.cache",
    "share/icons/HighContrastLargePrintInverse/icon-theme.cache",
    "share/icons/LargePrint/icon-theme.cache",
    "share/icons/LowContrast/icon-theme.cache",
    "share/icons/LowContrastLargePrint/icon-theme.cache",
    "share/icons/Sandy/icon-theme.cache",
    "share/icons/Smokey-Blue/icon-theme.cache",
    "share/icons/Smokey-Red/icon-theme.cache",
    "share/icons/gnome/icon-theme.cache",
    "share/pixmaps/mozilla.xpm",
    "{localstatedir}/log/scrollkeeper.log",
]

# Directories wholly owned by GNOME 2.10 whose contents are generated at install/runtime.
EXTRA_DIRS = [
    "etc/gconf/gconf.xml.defaults",
    "etc/gconf/gconf.xml.mandatory",
    "include/mozilla-1.7.13",
    "share/idl/mozilla-1.7.13",
    "{libdir}/mozilla-1.7.13",
    "{localstatedir}/gdm",
    "{localstatedir}/lib/scrollkeeper",
    "{localstatedir}/log/gdm",
]

# Filenames excluded by Meson install_subdir() calls in our subprojects.
EXCLUDED_SUBDIR_NAMES = {"meson.build", "Makefile.am", "Makefile.in"}


def read_option(build_dir: Path, name: str, default: str) -> str:
    opts = json.loads(
        subprocess.check_output(
            ["meson", "introspect", "--buildoptions", str(build_dir)],
            text=True,
        )
    )
    for opt in opts:
        if opt.get("name") == name:
            return str(opt.get("value", default))
    return default


def normalize_relpath(abs_path: str, prefix: str, libdir_rel: str) -> str | None:
    prefix_norm = prefix.rstrip("/") + "/"
    if not abs_path.startswith(prefix_norm):
        if abs_path.startswith("/"):
            return f"abs:{abs_path}"
        return None
    rel = abs_path[len(prefix_norm):]
    lib_prefix = libdir_rel.strip("/") + "/"
    if rel.startswith(lib_prefix):
        rel = "{libdir}/" + rel[len(lib_prefix):]
    return rel


def collect_manifest_entries(build_dir: Path) -> tuple[list[str], list[str]]:
    prefix = read_option(build_dir, "prefix", "/usr/local")
    libdir = read_option(build_dir, "libdir", "lib")
    if Path(libdir).is_absolute():
        libdir_rel = os.path.relpath(libdir, prefix)
    else:
        libdir_rel = libdir

    installed: dict[str, str] = json.loads(
        subprocess.check_output(
            ["meson", "introspect", "--installed", str(build_dir)],
            text=True,
        )
    )

    files: set[str] = set(EXTRA_FILES)
    dirs: set[str] = set(EXTRA_DIRS)

    for src, dst in installed.items():
        if os.path.isdir(src):
            for root, _dirnames, filenames in os.walk(src):
                for fn in filenames:
                    if fn in EXCLUDED_SUBDIR_NAMES or fn.endswith(".icon.in"):
                        continue
                    rel_in_src = os.path.relpath(os.path.join(root, fn), src)
                    full_dst = os.path.join(dst, rel_in_src)
                    norm = normalize_relpath(full_dst, prefix, libdir_rel)
                    if norm:
                        files.add(norm)
        else:
            norm = normalize_relpath(dst, prefix, libdir_rel)
            if norm:
                files.add(norm)

    return sorted(files), sorted(dirs)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("-C", "--build-dir", default="build", help="Configured Meson build directory.")
    parser.add_argument(
        "-o",
        "--output",
        default="manifests/installed-paths.txt",
        help="Output manifest path (default: manifests/installed-paths.txt).",
    )
    args = parser.parse_args(argv)

    build_dir = Path(args.build_dir).resolve()
    files, dirs = collect_manifest_entries(build_dir)

    out_path = Path(args.output)
    out_path.parent.mkdir(parents=True, exist_ok=True)
    lines = [
        "# GNOME 2.10 installed paths manifest (relative to install prefix).",
        "# Generated by tools/generate_install_manifest.py; used by uninstall.sh",
        "# to support uninstalling already-installed environments without a build dir.",
        "# Lines prefixed with 'dir:' are GNOME-owned directories removed recursively.",
        "# Lines prefixed with 'abs:' are absolute host paths outside the prefix.",
        "# '{libdir}' expands to the prefix library directory (lib, lib64, lib/<triplet>).",
        "# '{localstatedir}' expands to the Meson localstatedir (/var/local for /usr/local, /var for /usr, <prefix>/var otherwise).",
    ]
    for d in dirs:
        lines.append(f"dir:{d}")
    lines.extend(files)
    out_path.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"Wrote {len(files)} file entries and {len(dirs)} directory entries to {out_path}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
