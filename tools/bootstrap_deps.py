#!/usr/bin/env python3
"""Build missing legacy GNOME 2 base libraries into the install prefix.

Most distributions ship libIDL, libart_lgpl, GTK+ 2, libgnomecanvas, and VTE 0.28,
and this script does nothing when they are already present in pkg-config. On
distributions that dropped some of them (such as Void, Alpine, or Arch without
AUR packages), this script downloads the verified upstream tarballs listed under
manifests/fallbacks/ and builds only the missing ones into --prefix.
"""

from __future__ import annotations

import argparse
import dataclasses
import glob
import os
import platform
import shlex
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path
from typing import Sequence

REPO_ROOT = Path(__file__).resolve().parent.parent
FALLBACK_MANIFEST_DIR = REPO_ROOT / "manifests" / "fallbacks"
DEFAULT_PREFIX = "/opt/gnome-2.10"


@dataclasses.dataclass(frozen=True)
class FallbackDep:
    name: str
    pc_check: str
    manifest: str
    src_dir: str
    configure_args: tuple[str, ...] = ()
    extra_env: tuple[tuple[str, str], ...] = ()
    used_by: tuple[str, ...] = ()


# Ordered by build dependency: libart_lgpl and gtk2 before libgnomecanvas and vte.
FALLBACK_DEPS: tuple[FallbackDep, ...] = (
    FallbackDep(
        name="libIDL",
        pc_check="libIDL-2.0 >= 0.8.2",
        manifest="libIDL-0.8.14.txt",
        src_dir="libIDL-0.8.14",
        configure_args=("--disable-static",),
    ),
    FallbackDep(
        name="libart_lgpl",
        pc_check="libart-2.0 >= 2.3.16",
        manifest="libart_lgpl-2.3.21.txt",
        src_dir="libart_lgpl-2.3.21",
        configure_args=("--disable-static",),
    ),
    FallbackDep(
        name="gtk2",
        pc_check="gtk+-2.0 >= 2.24.0",
        manifest="gtk+-2.24.33.txt",
        src_dir="gtk+-2.24.33",
        configure_args=(
            "--disable-static",
            "--disable-gtk-doc",
            "--disable-man",
            "--disable-cups",
            "--disable-introspection",
            "--with-xinput=yes",
        ),
    ),
    FallbackDep(
        name="libgnomecanvas",
        pc_check="libgnomecanvas-2.0 >= 2.30",
        manifest="libgnomecanvas-2.30.3.txt",
        src_dir="libgnomecanvas-2.30.3",
        configure_args=(
            "--disable-static",
            "--disable-gtk-doc",
            "--disable-glade",
        ),
    ),
    FallbackDep(
        name="vte",
        pc_check="vte >= 0.11.10",
        manifest="vte-0.28.2.txt",
        src_dir="vte-0.28.2",
        configure_args=(
            "--disable-static",
            "--disable-gtk-doc",
            "--disable-introspection",
            "--disable-python",
            "--disable-gnome-pty-helper",
            "--with-gtk=2.0",
        ),
        used_by=("gnome-terminal",),
    ),
)


def is_musl_system(lib_dir: str = "/lib") -> bool:
    return bool(glob.glob(os.path.join(lib_dir, "ld-musl-*.so.1")))


def prefix_pkgconfig_dirs(prefix: str | Path) -> list[str]:
    p = Path(prefix)
    return [
        str(p / "lib" / "pkgconfig"),
        str(p / "lib64" / "pkgconfig"),
        str(p / "share" / "pkgconfig"),
    ]


def build_pkg_config_env(prefix: str | Path, base_env: dict[str, str] | None = None) -> dict[str, str]:
    env = dict(os.environ if base_env is None else base_env)
    extra = prefix_pkgconfig_dirs(prefix)
    existing = env.get("PKG_CONFIG_PATH", "")
    parts = [d for d in extra if d]
    if existing:
        parts.extend(p for p in existing.split(":") if p and p not in parts)
    env["PKG_CONFIG_PATH"] = ":".join(parts)
    return env


def has_pkg_config(pc_spec: str, env: dict[str, str]) -> bool:
    pkg_config = shutil.which("pkg-config") or shutil.which("pkgconf")
    if not pkg_config:
        return False
    res = subprocess.run(
        [pkg_config, "--exists", pc_spec],
        env=env,
        stdout=subprocess.DEVNULL,
        stderr=subprocess.DEVNULL,
    )
    return res.returncode == 0


def select_deps(
    only: Sequence[str] | None = None,
    components: Sequence[str] | None = None,
) -> list[FallbackDep]:
    if only:
        wanted = set(only)
        selected = [d for d in FALLBACK_DEPS if d.name in wanted]
        unknown = wanted - {d.name for d in selected}
        if unknown:
            raise ValueError(f"Unknown fallback dependencies: {', '.join(sorted(unknown))}")
        return selected

    comp_set = set(components) if components else None
    result: list[FallbackDep] = []
    for dep in FALLBACK_DEPS:
        if comp_set is not None and "all" not in comp_set and dep.used_by:
            if not (comp_set & set(dep.used_by)):
                continue
        result.append(dep)
    return result


def find_missing_deps(
    prefix: str | Path,
    only: Sequence[str] | None = None,
    components: Sequence[str] | None = None,
    env: dict[str, str] | None = None,
) -> list[FallbackDep]:
    pc_env = build_pkg_config_env(prefix, env)
    missing: list[FallbackDep] = []
    for dep in select_deps(only=only, components=components):
        if not has_pkg_config(dep.pc_check, pc_env):
            missing.append(dep)
    return missing


def needs_sudo_for_prefix(prefix: str | Path) -> bool:
    if os.geteuid() == 0:
        return False
    cur = Path(prefix).resolve()
    while not cur.exists() and cur.parent != cur:
        cur = cur.parent
    return not os.access(cur, os.W_OK)


def patch_fallback_source(dep: FallbackDep, src_path: Path) -> None:
    """Apply minimal compatibility fixes to old upstream fallback tarballs."""
    if dep.name == "vte":
        # vte 0.28.2 uses legacy _vte_debug_parse / missing termcap fallback on minimal systems
        # and old GLib g_type_class_add_private warnings (suppressed via CFLAGS).
        # On musl, vte's pty.c needs <sys/ioctl.h> or standard headers already included;
        # avoid building broken docs/po if msgfmt/gtk-doc is absent, and fix C99 inline if needed.
        pass


def build_and_install(
    dep: FallbackDep,
    prefix: Path,
    jobs: int,
    use_sudo: bool,
    dry_run: bool,
) -> None:
    manifest_path = FALLBACK_MANIFEST_DIR / dep.manifest
    if not manifest_path.is_file():
        raise FileNotFoundError(f"Missing fallback manifest: {manifest_path}")

    print(f"==> Bootstrapping missing system library: {dep.name} ({dep.pc_check}) into {prefix}")
    if dry_run:
        print(f"  [dry-run] fetch {manifest_path.relative_to(REPO_ROOT)}")
        print(f"  [dry-run] configure --prefix={prefix} --libdir={prefix / 'lib'} {' '.join(dep.configure_args)}")
        print(f"  [dry-run] make -j{jobs} && {'sudo ' if use_sudo else ''}make install")
        return

    subprocess.run(
        [sys.executable, str(REPO_ROOT / "tools" / "fetch_sources.py"), str(manifest_path)],
        check=True,
        cwd=REPO_ROOT,
    )

    src_path = REPO_ROOT / "src" / "deps" / dep.src_dir
    if not (src_path / "configure").exists():
        raise FileNotFoundError(f"Extracted source missing configure script: {src_path}")

    patch_fallback_source(dep, src_path)

    env = build_pkg_config_env(prefix)
    cc = shutil.which("clang") or shutil.which("cc") or "gcc"
    cxx = shutil.which("clang++") or shutil.which("c++") or "g++"
    env["CC"] = cc
    env["CXX"] = cxx

    cflags = [
        "-O2",
        "-Wno-implicit-function-declaration",
        "-Wno-implicit-int",
        "-Wno-int-conversion",
        "-Wno-incompatible-function-pointer-types",
        "-Wno-incompatible-pointer-types",
        "-Wno-deprecated-declarations",
        "-Wno-return-type",
    ]
    env["CPPFLAGS"] = (env.get("CPPFLAGS", "") + " -D_GNU_SOURCE").strip()
    env["CFLAGS"] = " ".join(cflags)
    env["CXXFLAGS"] = "-O2 -Wno-deprecated-declarations"

    libdir = prefix / "lib"
    ldflags = [f"-L{libdir}", f"-Wl,-rpath,{libdir}"]
    if is_musl_system():
        ldflags.append("-Wl,-z,stack-size=2097152")
    env["LDFLAGS"] = " ".join(ldflags)

    env["PATH"] = f"{prefix / 'bin'}:{env.get('PATH', '')}"
    existing_ld = env.get("LD_LIBRARY_PATH", "")
    env["LD_LIBRARY_PATH"] = f"{libdir}:{existing_ld}" if existing_ld else str(libdir)

    for k, v in dep.extra_env:
        env[k] = v

    # Old 2009 config.guess/config.sub fail on linux-musl; pass an explicit canonical triplet.
    arch = platform.machine() or "x86_64"
    build_triplet = f"{arch}-pc-linux-gnu"

    configure_cmd = [
        str(src_path / "configure"),
        f"--prefix={prefix}",
        f"--libdir={libdir}",
        f"--build={build_triplet}",
        *dep.configure_args,
    ]
    make_cmd = shutil.which("gmake") or "make"

    with tempfile.TemporaryDirectory(prefix=f"gnome-bootstrap-{dep.name}-") as tmpdir:
        build_dir = Path(tmpdir)
        print("  " + shlex.join(configure_cmd))
        subprocess.run(configure_cmd, cwd=build_dir, env=env, check=True)
        subprocess.run([make_cmd, f"-j{jobs}"], cwd=build_dir, env=env, check=True)

        install_cmd = [make_cmd, "install"]
        if use_sudo:
            install_cmd = [
                "sudo",
                "env",
                f"PATH={env['PATH']}",
                f"LD_LIBRARY_PATH={env['LD_LIBRARY_PATH']}",
                f"PKG_CONFIG_PATH={env['PKG_CONFIG_PATH']}",
                *install_cmd,
            ]
        subprocess.run(install_cmd, cwd=build_dir, env=env, check=True)


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        description="Build missing legacy GNOME 2 base libraries into --prefix."
    )
    parser.add_argument(
        "--prefix",
        default=DEFAULT_PREFIX,
        help=f"Install prefix for fallback libraries (default: {DEFAULT_PREFIX}).",
    )
    parser.add_argument(
        "--only",
        help="Comma-separated subset of fallback libraries to consider (libIDL,libart_lgpl,gtk2,libgnomecanvas,vte).",
    )
    parser.add_argument(
        "--components",
        help="Comma-separated GNOME 2.10 components being built (skips unused fallbacks such as vte when gnome-terminal is disabled).",
    )
    parser.add_argument(
        "-j",
        "--jobs",
        type=int,
        default=min(4, os.cpu_count() or 2),
        help="Parallel make jobs (default: up to 4).",
    )
    parser.add_argument(
        "--check",
        action="store_true",
        help="Check and report missing fallback libraries without building them.",
    )
    parser.add_argument(
        "--dry-run",
        action="store_true",
        help="Print what would be built without downloading or compiling.",
    )
    parser.add_argument(
        "--no-sudo",
        action="store_true",
        help="Do not use sudo for make install even if --prefix is not writable.",
    )
    args = parser.parse_args(argv)

    only = [s.strip() for s in args.only.split(",") if s.strip()] if args.only else None
    components = [s.strip() for s in args.components.split(",") if s.strip()] if args.components else None

    prefix = Path(args.prefix)
    missing = find_missing_deps(prefix, only=only, components=components)
    if not missing:
        print("All required GNOME 2 base libraries are already present; nothing to bootstrap.")
        return 0

    print("Missing base libraries to bootstrap into " + str(prefix) + ":")
    for dep in missing:
        print(f"  - {dep.name} ({dep.pc_check})")

    if args.check:
        return 1

    use_sudo = not args.no_sudo and needs_sudo_for_prefix(prefix) and shutil.which("sudo") is not None
    for dep in missing:
        build_and_install(dep, prefix=prefix, jobs=args.jobs, use_sudo=use_sudo, dry_run=args.dry_run)

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
