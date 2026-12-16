#!/usr/bin/env python3
"""Update Freedesktop MIME and desktop application caches after installation."""

from __future__ import annotations

import argparse
import os
import shutil
import subprocess
import sys
from pathlib import Path


def parse_desktop_mime_types(desktop_file: Path) -> list[str]:
    in_entry = False
    hidden = False
    mime_types: list[str] = []
    for raw in desktop_file.read_text(encoding="utf-8", errors="replace").splitlines():
        line = raw.strip()
        if not line or line.startswith("#"):
            continue
        if line.startswith("[") and line.endswith("]"):
            in_entry = line == "[Desktop Entry]"
            continue
        if not in_entry or "=" not in line:
            continue
        key, value = line.split("=", 1)
        key = key.strip()
        value = value.strip()
        if key == "Hidden" and value.lower() == "true":
            hidden = True
        elif key == "MimeType":
            mime_types.extend(item.strip() for item in value.split(";") if item.strip())
    return [] if hidden else mime_types


def write_mimeinfo_cache(apps_dir: Path) -> Path:
    mime_map: dict[str, list[str]] = {}
    for desktop_file in sorted(apps_dir.glob("*.desktop")):
        for mime_type in parse_desktop_mime_types(desktop_file):
            apps = mime_map.setdefault(mime_type, [])
            if desktop_file.name not in apps:
                apps.append(desktop_file.name)

    lines = ["[MIME Cache]"]
    for mime_type in sorted(mime_map):
        lines.append(f"{mime_type}={';'.join(mime_map[mime_type])};")

    cache_file = apps_dir / "mimeinfo.cache"
    cache_file.write_text("\n".join(lines) + "\n", encoding="utf-8")
    return cache_file


def update_applications_cache(apps_dir: Path, dry_run: bool = False) -> None:
    if not apps_dir.is_dir():
        return
    tool = shutil.which("update-desktop-database")
    if tool:
        cmd = [tool, "-q", str(apps_dir)]
        print(f"  $ {' '.join(cmd)}")
        if not dry_run:
            subprocess.run(cmd, check=True)
    else:
        print(f"  write {apps_dir / 'mimeinfo.cache'}")
        if not dry_run:
            write_mimeinfo_cache(apps_dir)


def update_mime_cache(mime_dir: Path, dry_run: bool = False) -> None:
    if not (mime_dir / "packages").is_dir():
        return
    tool = shutil.which("update-mime-database")
    if not tool:
        return
    cmd = [tool, str(mime_dir)]
    print(f"  $ {' '.join(cmd)}")
    if not dry_run:
        subprocess.run(cmd, check=True)


def resolve_datadir(arg: str) -> Path:
    path = Path(arg)
    if path.is_absolute():
        return path
    prefix = os.environ.get("MESON_INSTALL_DESTDIR_PREFIX") or os.environ.get("MESON_INSTALL_PREFIX")
    if prefix:
        return Path(prefix) / path
    return path.resolve()


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("datadir", help="Data directory (absolute, or relative to MESON_INSTALL_PREFIX).")
    parser.add_argument("--dry-run", action="store_true", help="Print actions without writing files.")
    args = parser.parse_args(argv)

    if os.environ.get("DESTDIR"):
        return 0

    datadir = resolve_datadir(args.datadir)
    update_applications_cache(datadir / "applications", dry_run=args.dry_run)
    update_mime_cache(datadir / "mime", dry_run=args.dry_run)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
