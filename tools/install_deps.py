#!/usr/bin/env python3
"""Install GNOME 2.10 build and runtime dependencies for the host Linux distribution."""

from __future__ import annotations

import argparse
import glob
import os
import shlex
import shutil
import subprocess
import sys
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parent.parent
DOCS_DIR = REPO_ROOT / "docs"

DISTRO_MANIFESTS: dict[str, Path] = {
    "debian": DOCS_DIR / "debian-13-packages.txt",
    "devuan": DOCS_DIR / "devuan-packages.txt",
    "fedora": DOCS_DIR / "fedora-packages.txt",
    "arch": DOCS_DIR / "arch-packages.txt",
    "void": DOCS_DIR / "void-packages.txt",
    "alpine": DOCS_DIR / "alpine-packages.txt",
}

DISTRO_NOTES: dict[str, list[str]] = {
    "arch": [
        "Missing legacy GTK 2 libraries (gtk2, libart_lgpl, libgnomecanvas) are built automatically into your prefix by tools/bootstrap_deps.py unless already installed from the AUR.",
    ],
    "alpine": [
        "Missing legacy GNOME 2 libraries (libIDL, libgnomecanvas) are built automatically into your prefix by tools/bootstrap_deps.py.",
    ],
}


def parse_os_release(path: str | Path = "/etc/os-release") -> dict[str, str]:
    result: dict[str, str] = {}
    p = Path(path)
    if not p.is_file():
        return result
    for raw in p.read_text(encoding="utf-8", errors="replace").splitlines():
        line = raw.strip()
        if not line or line.startswith("#") or "=" not in line:
            continue
        key, value = line.split("=", 1)
        value = value.strip()
        if len(value) >= 2 and value[0] == value[-1] and value[0] in ("'", '"'):
            value = value[1:-1]
        result[key.strip()] = value
    return result


def detect_distro(os_release_path: str | Path = "/etc/os-release") -> str | None:
    info = parse_os_release(os_release_path)
    distro_id = info.get("ID", "").lower()
    id_like = set(info.get("ID_LIKE", "").lower().split())

    if distro_id == "devuan":
        return "devuan"
    if distro_id in {"debian", "ubuntu", "linuxmint", "pop", "raspbian"} or "debian" in id_like:
        return "debian"
    if distro_id in {"fedora", "rhel", "centos", "rocky", "almalinux", "ol"} or (
        {"fedora", "rhel"} & id_like
    ):
        return "fedora"
    if distro_id in {"arch", "artix", "endeavouros", "manjaro", "cachyos"} or "arch" in id_like:
        return "arch"
    if distro_id == "void":
        return "void"
    if distro_id == "alpine":
        return "alpine"
    return None


def is_musl_system(lib_dir: str = "/lib") -> bool:
    return bool(glob.glob(os.path.join(lib_dir, "ld-musl-*.so.1")))


OPTIONAL_MARK = "?"


def read_manifest(distro: str) -> list[str]:
    lines = DISTRO_MANIFESTS[distro].read_text(encoding="utf-8").splitlines()
    return [line.strip() for line in lines if line.strip() and not line.strip().startswith("#")]


def optional_packages(distro: str) -> set[str]:
    """Packages marked with "?": a release may lack them, and bootstrap_deps.py builds what they provide."""
    return {line[1:] for line in read_manifest(distro) if line.startswith(OPTIONAL_MARK)}


def apt_policy_has_candidate(policy_output: str) -> bool:
    for line in policy_output.splitlines():
        key, _, value = line.strip().partition(":")
        if key == "Candidate":
            return value.strip() not in ("", "(none)")
    return False


def apt_has_candidate(package: str) -> bool:
    result = subprocess.run(["apt-cache", "policy", package], capture_output=True, text=True, check=False)
    return apt_policy_has_candidate(result.stdout)


def load_packages(distro: str, non_systemd: bool = False, musl: bool | None = None) -> list[str]:
    if musl is None:
        musl = is_musl_system()
    packages: list[str] = []
    for line in read_manifest(distro):
        line = line.removeprefix(OPTIONAL_MARK)
        if non_systemd and distro == "arch" and line == "systemd-libs":
            continue
        if musl and distro == "void" and line == "glibc-locales":
            continue
        packages.append(line)
    return packages


def build_install_commands(
    distro: str,
    packages: list[str],
    assume_yes: bool = False,
    use_sudo: bool = True,
) -> list[list[str]]:
    prefix = ["sudo"] if (use_sudo and os.geteuid() != 0) else []
    if distro in {"debian", "devuan"}:
        update = prefix + ["apt-get", "update"]
        install = prefix + ["apt-get", "install", "--no-install-recommends"]
        if assume_yes:
            install.append("-y")
        install.extend(packages)
        return [update, install]
    if distro == "fedora":
        install = prefix + ["dnf", "install"]
        if assume_yes:
            install.append("-y")
        install.extend(packages)
        return [install]
    if distro == "arch":
        install = prefix + ["pacman", "-Sy", "--needed"]
        if assume_yes:
            install.append("--noconfirm")
        install.extend(packages)
        return [install]
    if distro == "void":
        install = prefix + ["xbps-install", "-S"]
        if assume_yes:
            install.append("-y")
        install.extend(packages)
        return [install]
    if distro == "alpine":
        install = prefix + ["apk", "add"]
        install.extend(packages)
        return [install]
    raise ValueError(f"Unsupported distribution: {distro}")


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        description="Install GNOME 2.10 build and runtime dependencies for the host distribution."
    )
    parser.add_argument(
        "--distro",
        choices=sorted(DISTRO_MANIFESTS),
        help="Override auto-detected distribution.",
    )
    parser.add_argument(
        "--non-systemd",
        action="store_true",
        help="Skip systemd-specific packages where applicable (for example Artix Linux).",
    )
    parser.add_argument(
        "--dry-run",
        action="store_true",
        help="Print the package manager commands without running them.",
    )
    parser.add_argument(
        "-y",
        "--yes",
        action="store_true",
        help="Pass non-interactive confirmation flags to the package manager.",
    )
    parser.add_argument(
        "--no-sudo",
        action="store_true",
        help="Run commands directly without sudo.",
    )
    parser.add_argument(
        "--prefix",
        default="/usr/local",
        help="Install prefix for any fallback base libraries missing from the distribution (default: /usr/local).",
    )
    parser.add_argument(
        "--skip-bootstrap",
        action="store_true",
        help="Only install distribution packages; do not build missing fallback libraries.",
    )
    parser.add_argument(
        "--print-packages",
        action="store_true",
        help="Print the resolved package list one per line and exit.",
    )
    args = parser.parse_args(argv)

    distro = args.distro or detect_distro()
    if distro is None:
        print(
            "Could not identify the distribution from /etc/os-release. "
            f"Pass --distro with one of: {', '.join(sorted(DISTRO_MANIFESTS))}.",
            file=sys.stderr,
        )
        return 1

    packages = load_packages(distro, non_systemd=args.non_systemd)
    if args.print_packages:
        for pkg in packages:
            print(pkg)
        return 0

    use_sudo = not args.no_sudo and shutil.which("sudo") is not None
    commands = build_install_commands(
        distro,
        packages,
        assume_yes=args.yes,
        use_sudo=use_sudo,
    )

    print(f"Distribution: {distro} ({len(packages)} packages)")
    for cmd in commands:
        print("  " + shlex.join(cmd))

    if not args.dry_run:
        optional = optional_packages(distro)
        if optional:
            # The package index has to be current before it can say what the release has.
            subprocess.run(commands[0], check=True)
            absent = sorted(pkg for pkg in optional if not apt_has_candidate(pkg))
            if absent:
                print("Not in this release, built from source instead when needed: " + ", ".join(absent))
            packages = [pkg for pkg in packages if pkg not in absent]
            commands = build_install_commands(distro, packages, assume_yes=args.yes, use_sudo=use_sudo)[1:]
        for cmd in commands:
            subprocess.run(cmd, check=True)

    if not args.skip_bootstrap:
        bootstrap_cmd = [
            sys.executable,
            str(REPO_ROOT / "tools" / "bootstrap_deps.py"),
            "--prefix",
            args.prefix,
        ]
        if args.dry_run:
            bootstrap_cmd.append("--dry-run")
        if args.no_sudo:
            bootstrap_cmd.append("--no-sudo")
        print()
        print("Bootstrapping any base libraries missing from the distribution:")
        print("  " + shlex.join(bootstrap_cmd))
        subprocess.run(bootstrap_cmd, check=True, cwd=REPO_ROOT)

    notes = list(DISTRO_NOTES.get(distro, []))
    if is_musl_system() and distro != "alpine":
        notes.append(
            "Detected musl libc. Configure Meson with --native-file meson/clang-musl.ini for a 2 MiB default thread stack."
        )
    if notes:
        print()
        for line in notes:
            print(line)

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
