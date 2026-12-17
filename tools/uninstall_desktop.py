#!/usr/bin/env python3
"""Uninstall GNOME 2.10 and clean up host OS integration.

Supports both:
- Freshly built environments (reads build/meson-logs/install-log.txt,
  meson introspect --installed, and <prefix>/share/gnome-2.10/installed-files.txt)
- Already-installed environments without a build directory or prior install log
  (uses manifests/installed-paths.txt with automatic multiarch/lib64 libdir
  discovery)
"""

from __future__ import annotations

import argparse
import glob
import json
import os
import platform
import shlex
import shutil
import subprocess
import sys
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parent.parent
DEFAULT_MANIFEST = REPO_ROOT / "manifests" / "installed-paths.txt"

# Top-level system prefixes that must never be removed themselves.
PROTECTED_DIRS = {
    Path("/"),
    Path("/bin"),
    Path("/etc"),
    Path("/lib"),
    Path("/lib64"),
    Path("/opt"),
    Path("/sbin"),
    Path("/usr"),
    Path("/usr/local"),
    Path("/var"),
}

# Standard FHS subdirectories inside a shared prefix (never removed if non-empty,
# and kept when inside /usr or /usr/local).
SHARED_PREFIX_SUBDIRS = {
    "bin",
    "etc",
    "include",
    "lib",
    "lib64",
    "libexec",
    "sbin",
    "share",
    "var",
}


def is_musl_system(lib_dir: str = "/lib") -> bool:
    return bool(glob.glob(os.path.join(lib_dir, "ld-musl-*.so.1")))


def detect_init_system(root: Path = Path("/")) -> str:
    if (root / "run/systemd/system").exists():
        return "systemd"
    if (
        (root / "run/openrc").exists()
        or (root / "sbin/openrc-run").exists()
        or (root / "usr/sbin/openrc-run").exists()
    ):
        return "openrc"
    if (root / "etc/runit").exists() or (root / "run/runit").exists():
        return "runit"
    if (root / "etc/init.d").exists():
        return "sysvinit"
    return "none"


def find_admin_tool(name: str) -> str | None:
    search_path = os.environ.get("PATH", "") + ":/usr/sbin:/sbin:/usr/local/sbin"
    return shutil.which(name, path=search_path)


def run_cmd(cmd: list[str], dry_run: bool, check: bool = False) -> int:
    print("  $ " + shlex.join(cmd))
    if dry_run:
        return 0
    res = subprocess.run(cmd, check=check)
    return res.returncode


def host_path(root: Path, abs_path: Path) -> Path:
    """Map an absolute logical path onto a test/staging root."""
    if root == Path("/"):
        return abs_path
    return root / str(abs_path).lstrip("/")


def read_config_prefix(repo_root: Path) -> str | None:
    cfg = repo_root / ".config"
    if not cfg.is_file():
        return None
    for raw in cfg.read_text(encoding="utf-8", errors="replace").splitlines():
        if raw.startswith('CONFIG_PREFIX="') and raw.endswith('"'):
            return raw[len('CONFIG_PREFIX="'):-1]
    return None


def read_build_options(build_dir: Path) -> dict[str, str]:
    try:
        out = subprocess.check_output(
            ["meson", "introspect", "--buildoptions", str(build_dir)],
            text=True,
            stderr=subprocess.DEVNULL,
        )
        options = json.loads(out)
    except (OSError, subprocess.SubprocessError, json.JSONDecodeError):
        return {}
    values: dict[str, str] = {}
    for opt in options:
        name = opt.get("name")
        if name in {"prefix", "libdir", "sysconfdir", "datadir", "sbindir", "localstatedir", "init_system"}:
            values[name] = str(opt.get("value", ""))
    return values


def resolve_path(prefix: Path, raw: str) -> Path:
    p = Path(raw)
    return p if p.is_absolute() else prefix / p


def discover_libdirs(
    prefix: Path,
    configured_libdir: str | None = None,
    root: Path = Path("/"),
) -> list[str]:
    """Return candidate relative libdir names under prefix (e.g. lib, lib64, lib/x86_64-linux-gnu)."""
    candidates: list[str] = []

    def add(rel: str) -> None:
        norm = rel.strip("/")
        if norm and norm not in candidates:
            candidates.append(norm)

    if configured_libdir:
        p = Path(configured_libdir)
        if p.is_absolute():
            try:
                add(str(p.relative_to(prefix)))
            except ValueError:
                pass
        else:
            add(configured_libdir)

    # Check /etc/ld.so.conf.d/gnome-2.10.conf if present.
    ld_conf = host_path(root, Path("/etc/ld.so.conf.d/gnome-2.10.conf"))
    if ld_conf.is_file():
        for raw in ld_conf.read_text(encoding="utf-8", errors="replace").splitlines():
            line = raw.strip()
            if line and not line.startswith("#"):
                try:
                    add(str(Path(line).relative_to(prefix)))
                except ValueError:
                    pass

    # Check standard libdirs and Debian/Ubuntu multiarch subdirs under <prefix>/lib/.
    add("lib")
    add("lib64")
    prefix_lib = host_path(root, prefix / "lib")
    if prefix_lib.is_dir():
        for child in sorted(prefix_lib.iterdir()):
            if child.is_dir() and "-linux-" in child.name:
                add(f"lib/{child.name}")

    return candidates


def default_localstatedir(prefix: Path) -> Path:
    if prefix == Path("/usr/local"):
        return Path("/var/local")
    if prefix == Path("/usr"):
        return Path("/var")
    return prefix / "var"


def load_manifest_entries(
    manifest_path: Path,
    prefix: Path,
    libdirs: list[str],
    localstatedir: Path | None = None,
) -> tuple[set[Path], set[Path]]:
    """Expand manifests/installed-paths.txt into logical absolute file paths and dir paths."""
    files: set[Path] = set()
    dirs: set[Path] = set()
    if not manifest_path.is_file():
        return files, dirs

    eff_var = localstatedir or default_localstatedir(prefix)

    for raw in manifest_path.read_text(encoding="utf-8", errors="replace").splitlines():
        line = raw.strip()
        if not line or line.startswith("#"):
            continue
        if line.startswith("abs:"):
            files.add(Path(line[4:]))
            continue
        is_dir = line.startswith("dir:")
        rel = line[4:] if is_dir else line
        if rel.startswith("{localstatedir}/"):
            target = eff_var / rel[len("{localstatedir}/"):]
            if is_dir:
                dirs.add(target)
            else:
                files.add(target)
        elif "{libdir}" in rel:
            for ld in libdirs:
                target = prefix / rel.replace("{libdir}", ld)
                if is_dir:
                    dirs.add(target)
                else:
                    files.add(target)
        else:
            target = prefix / rel
            if is_dir:
                dirs.add(target)
            else:
                files.add(target)

    return files, dirs


def load_install_log(log_path: Path) -> set[Path]:
    files: set[Path] = set()
    if not log_path.is_file():
        return files
    for raw in log_path.read_text(encoding="utf-8", errors="replace").splitlines():
        line = raw.strip()
        if line and not line.startswith("#") and line.startswith("/"):
            files.add(Path(line))
    return files


def load_build_installed(build_dir: Path) -> set[Path]:
    files: set[Path] = set()
    if not (build_dir / "build.ninja").is_file():
        return files
    files |= load_install_log(build_dir / "meson-logs" / "install-log.txt")
    try:
        data: dict[str, str] = json.loads(
            subprocess.check_output(
                ["meson", "introspect", "--installed", str(build_dir)],
                text=True,
                stderr=subprocess.DEVNULL,
            )
        )
    except (OSError, subprocess.SubprocessError, json.JSONDecodeError):
        return files

    for src, dst in data.items():
        if os.path.isdir(src):
            for walk_root, _dirnames, filenames in os.walk(src):
                for fn in filenames:
                    rel = os.path.relpath(os.path.join(walk_root, fn), src)
                    files.add(Path(dst) / rel)
        else:
            files.add(Path(dst))
    return files


def file_belongs_to_gnome210_gdm(path: Path, prefix: Path) -> bool:
    """Return True if an init/service script at `path` was installed by our GNOME 2.10 GDM."""
    if not path.is_file():
        return False
    try:
        text = path.read_text(encoding="utf-8", errors="replace")
    except OSError:
        return False
    if "gdm-binary" in text:
        if str(prefix) in text or "/usr/local/sbin/gdm-binary" in text or "/opt/gnome-2.10/sbin/gdm-binary" in text:
            return True
    return False


def files_have_same_content(a: Path, b: Path) -> bool:
    try:
        return a.is_file() and b.is_file() and a.read_bytes() == b.read_bytes()
    except OSError:
        return False


def remove_gdm_service(
    init_system: str,
    prefix: Path,
    sysconfdir: Path,
    dry_run: bool,
    stop_gdm: bool = False,
    root: Path = Path("/"),
) -> bool:
    """Disable and remove our GNOME 2.10 GDM service & PAM files. Returns True if ours was found."""
    found_ours = False

    # Check systemd unit
    systemd_unit = host_path(root, Path("/etc/systemd/system/gdm.service"))
    if file_belongs_to_gnome210_gdm(systemd_unit, prefix):
        found_ours = True
        if root == Path("/"):
            systemctl = find_admin_tool("systemctl")
            if systemctl:
                if stop_gdm and Path("/run/systemd/system").is_dir():
                    run_cmd([systemctl, "stop", "gdm.service"], dry_run)
                run_cmd([systemctl, "disable", "gdm.service"], dry_run)
        print(f"  remove {systemd_unit}")
        if not dry_run:
            systemd_unit.unlink(missing_ok=True)
        if root == Path("/") and Path("/run/systemd/system").is_dir():
            systemctl = find_admin_tool("systemctl")
            if systemctl:
                run_cmd([systemctl, "daemon-reload"], dry_run)

    # Check sysvinit / OpenRC script
    init_script = host_path(root, Path("/etc/init.d/gdm"))
    if file_belongs_to_gnome210_gdm(init_script, prefix):
        found_ours = True
        if root == Path("/"):
            if init_system == "openrc":
                rc_service = find_admin_tool("rc-service")
                rc_update = find_admin_tool("rc-update")
                if stop_gdm and rc_service:
                    run_cmd([rc_service, "gdm", "stop"], dry_run)
                if rc_update:
                    run_cmd([rc_update, "del", "gdm", "default"], dry_run)
            else:
                if stop_gdm:
                    run_cmd([str(init_script), "stop"], dry_run)
                update_rc = find_admin_tool("update-rc.d")
                if update_rc:
                    run_cmd([update_rc, "-f", "gdm", "remove"], dry_run)
        print(f"  remove {init_script}")
        if not dry_run:
            init_script.unlink(missing_ok=True)

    # Check runit service
    runit_dir = host_path(root, Path("/etc/sv/gdm"))
    if file_belongs_to_gnome210_gdm(runit_dir / "run", prefix):
        found_ours = True
        if root == Path("/") and stop_gdm:
            sv = find_admin_tool("sv")
            if sv:
                run_cmd([sv, "down", "gdm"], dry_run)
        for link_rel in (
            Path("/var/service/gdm"),
            Path("/etc/runit/runsvdir/default/gdm"),
            Path("/etc/service/gdm"),
        ):
            link = host_path(root, link_rel)
            if link.is_symlink() or link.exists():
                print(f"  remove {link}")
                if not dry_run:
                    if link.is_symlink() or link.is_file():
                        link.unlink(missing_ok=True)
                    elif link.is_dir():
                        shutil.rmtree(link)
        print(f"  remove {runit_dir}")
        if not dry_run:
            shutil.rmtree(runit_dir, ignore_errors=True)

    # Remove PAM copies in /etc/pam.d only when our GDM was installed (or matches our prefix copy)
    pam_src_dir = host_path(root, sysconfdir / "pam.d")
    pam_dst_dir = host_path(root, Path("/etc/pam.d"))
    if pam_src_dir != pam_dst_dir:
        for name in ("gdm", "gdm-autologin"):
            dst = pam_dst_dir / name
            src = pam_src_dir / name
            if dst.is_file() and (found_ours or files_have_same_content(src, dst)):
                print(f"  remove {dst}")
                if not dry_run:
                    dst.unlink(missing_ok=True)

    return found_ours


def remove_gdm_user_and_group(dry_run: bool) -> None:
    try:
        import grp
        import pwd

        try:
            pwd.getpwnam("gdm")
            has_user = True
        except KeyError:
            has_user = False

        try:
            grp.getgrnam("gdm")
            has_group = True
        except KeyError:
            has_group = False
    except ImportError:
        return

    if has_user:
        userdel = find_admin_tool("userdel")
        deluser = find_admin_tool("deluser")
        if userdel:
            run_cmd([userdel, "gdm"], dry_run)
        elif deluser:
            run_cmd([deluser, "gdm"], dry_run)

    if has_group:
        groupdel = find_admin_tool("groupdel")
        delgroup = find_admin_tool("delgroup")
        if groupdel:
            run_cmd([groupdel, "gdm"], dry_run)
        elif delgroup:
            run_cmd([delgroup, "gdm"], dry_run)


def unconfigure_dynamic_linker(
    prefix: Path,
    libdirs: list[str],
    musl: bool,
    dry_run: bool,
    root: Path = Path("/"),
) -> None:
    if prefix == Path("/usr"):
        return

    if musl:
        arch = platform.machine()
        path_file = host_path(root, Path(f"/etc/ld-musl-{arch}.path"))
        if path_file.is_file():
            # Keep standard system library directories; only strip custom prefix libdirs.
            standard = {"/lib", "/usr/local/lib", "/usr/lib"}
            remove_set = {str(prefix / ld) for ld in libdirs} - standard
            lines = [
                line.strip()
                for line in path_file.read_text(encoding="utf-8", errors="replace").splitlines()
                if line.strip()
            ]
            new_lines = [line for line in lines if line not in remove_set]
            if new_lines != lines:
                print(f"  update {path_file}")
                if not dry_run:
                    path_file.write_text("\n".join(new_lines) + "\n", encoding="utf-8")
    else:
        conf_file = host_path(root, Path("/etc/ld.so.conf.d/gnome-2.10.conf"))
        if conf_file.is_file():
            print(f"  remove {conf_file}")
            if not dry_run:
                conf_file.unlink(missing_ok=True)
        if root == Path("/"):
            ldconfig = find_admin_tool("ldconfig") or "/sbin/ldconfig"
            if Path(ldconfig).exists():
                run_cmd([ldconfig], dry_run)


def unregister_xsessions(datadir: Path, dry_run: bool, root: Path = Path("/")) -> None:
    if datadir in {Path("/usr/share"), Path("/usr/local/share")}:
        return
    xsession_dst_dir = host_path(root, Path("/usr/local/share/xsessions"))
    for name in ("gnome-2.10.desktop", "gnome.desktop"):
        link = xsession_dst_dir / name
        if link.is_symlink():
            target = os.readlink(link)
            if target.startswith(str(datadir)):
                print(f"  remove {link}")
                if not dry_run:
                    link.unlink(missing_ok=True)


def prune_empty_parents(
    start_dirs: set[Path],
    prefix: Path,
    dry_run: bool,
    root: Path = Path("/"),
) -> int:
    """Remove empty parent directories bottom-up without removing protected/shared roots."""
    host_prefix = host_path(root, prefix)
    is_shared_prefix = prefix in {Path("/usr"), Path("/usr/local")}
    protected = {host_path(root, p) for p in PROTECTED_DIRS}
    if is_shared_prefix:
        for sub in SHARED_PREFIX_SUBDIRS:
            protected.add(host_prefix / sub)

    removed = 0
    # Expand all candidate ancestor directories up to host_prefix.
    candidates: set[Path] = set()
    for d in start_dirs:
        cur = d
        while cur != cur.parent:
            if cur in protected:
                break
            try:
                cur.relative_to(host_prefix)
            except ValueError:
                break
            candidates.add(cur)
            if cur == host_prefix:
                break
            cur = cur.parent

    # Sort deepest first so empty child directories are removed before parents.
    for d in sorted(candidates, key=lambda p: len(p.parts), reverse=True):
        if d in protected or not d.is_dir() or d.is_symlink():
            continue
        try:
            if not any(d.iterdir()):
                if not dry_run:
                    d.rmdir()
                removed += 1
        except OSError:
            pass
    return removed


def refresh_desktop_caches(datadir: Path, dry_run: bool, root: Path = Path("/")) -> None:
    import update_desktop_cache

    apps_dir = host_path(root, datadir / "applications")
    if apps_dir.is_dir():
        remaining_desktop = list(apps_dir.glob("*.desktop"))
        if remaining_desktop:
            update_desktop_cache.update_applications_cache(apps_dir, dry_run=dry_run)
        else:
            cache = apps_dir / "mimeinfo.cache"
            if cache.is_file():
                print(f"  remove {cache}")
                if not dry_run:
                    cache.unlink(missing_ok=True)

    mime_dir = host_path(root, datadir / "mime")
    if (mime_dir / "packages").is_dir() and any((mime_dir / "packages").iterdir()):
        update_desktop_cache.update_mime_cache(mime_dir, dry_run=dry_run)


def uninstall_gnome(
    prefix: Path,
    build_dir: Path | None = None,
    manifest_path: Path = DEFAULT_MANIFEST,
    init_system: str | None = None,
    keep_gdm: bool = False,
    stop_gdm: bool = False,
    remove_gdm_user: bool = False,
    dry_run: bool = False,
    root: Path = Path("/"),
) -> dict[str, int]:
    """Perform the full uninstall. Returns counts of removed files and directories."""
    opts: dict[str, str] = {}
    if build_dir and (build_dir / "build.ninja").is_file():
        opts = read_build_options(build_dir)

    sysconfdir = resolve_path(prefix, opts.get("sysconfdir", "etc"))
    datadir = resolve_path(prefix, opts.get("datadir", "share"))
    localstatedir = (
        resolve_path(prefix, opts["localstatedir"])
        if opts.get("localstatedir")
        else default_localstatedir(prefix)
    )
    libdirs = discover_libdirs(prefix, opts.get("libdir"), root=root)

    eff_init = init_system or opts.get("init_system", "auto")
    if eff_init in {"auto", "all"}:
        eff_init = detect_init_system(root=root)

    musl = is_musl_system(str(host_path(root, Path("/lib"))))

    # Gather paths from all available sources (saved manifest + build dir + bundled manifest).
    logical_files: set[Path] = set()
    logical_dirs: set[Path] = set()

    saved_manifest = host_path(root, datadir / "gnome-2.10" / "installed-files.txt")
    logical_files |= load_install_log(saved_manifest)

    if build_dir and (build_dir / "build.ninja").is_file():
        logical_files |= load_build_installed(build_dir)

    m_files, m_dirs = load_manifest_entries(
        manifest_path, prefix, libdirs, localstatedir=localstatedir
    )
    logical_files |= m_files
    logical_dirs |= m_dirs

    # Step 1: Disable/remove GDM service & PAM config (before deleting prefix files so
    # PAM comparison against <sysconfdir>/pam.d/gdm still works).
    if not keep_gdm:
        remove_gdm_service(
            eff_init,
            prefix,
            sysconfdir,
            dry_run=dry_run,
            stop_gdm=stop_gdm,
            root=root,
        )

    # Step 2: Remove installed files and symlinks.
    removed_files = 0
    touched_parents: set[Path] = set()

    for logical_file in sorted(logical_files):
        hp = host_path(root, logical_file)
        if hp.is_symlink() or hp.is_file():
            if dry_run:
                if removed_files < 25:
                    print(f"  remove {hp}")
            else:
                try:
                    hp.unlink()
                except OSError as exc:
                    print(f"  warning: could not remove {hp}: {exc}", file=sys.stderr)
                    continue
            removed_files += 1
            touched_parents.add(hp.parent)

    if dry_run and removed_files > 25:
        print(f"  ... ({removed_files - 25} more files)")

    # Step 3: Remove wholly GNOME-owned runtime/generated directories.
    removed_dirs = 0
    for logical_dir in sorted(logical_dirs):
        hp = host_path(root, logical_dir)
        if hp.is_dir() and not hp.is_symlink():
            print(f"  remove dir {hp}")
            if not dry_run:
                shutil.rmtree(hp, ignore_errors=True)
            removed_dirs += 1
            touched_parents.add(hp.parent)

    # Step 4: Clean up dynamic linker, xsession symlinks, and caches.
    unregister_xsessions(datadir, dry_run=dry_run, root=root)
    unconfigure_dynamic_linker(prefix, libdirs, musl=musl, dry_run=dry_run, root=root)
    refresh_desktop_caches(datadir, dry_run=dry_run, root=root)

    # Step 5: Prune empty parent directories under prefix.
    pruned_dirs = prune_empty_parents(touched_parents, prefix, dry_run=dry_run, root=root)

    # Step 6: Optionally remove gdm user/group.
    if remove_gdm_user and root == Path("/"):
        remove_gdm_user_and_group(dry_run=dry_run)

    return {
        "files": removed_files,
        "dirs": removed_dirs + pruned_dirs,
    }


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        description="Uninstall GNOME 2.10 and clean up host OS integration."
    )
    parser.add_argument(
        "--prefix",
        default=None,
        help="Install prefix to remove from (default: auto-detected from build dir, .config, or /usr/local).",
    )
    parser.add_argument(
        "-C",
        "--build-dir",
        default="build",
        help="Optional Meson build directory if still present (default: build).",
    )
    parser.add_argument(
        "--manifest",
        default=str(DEFAULT_MANIFEST),
        help="Fallback installed-paths manifest (default: manifests/installed-paths.txt).",
    )
    parser.add_argument(
        "--init",
        choices=["auto", "systemd", "sysvinit", "runit", "openrc", "none"],
        default=None,
        help="Override init system detection.",
    )
    parser.add_argument(
        "--keep-gdm",
        action="store_true",
        help="Do not disable or remove GDM service / PAM files.",
    )
    parser.add_argument(
        "--stop-gdm",
        action="store_true",
        help="Stop a running GDM service immediately (warning: ends any active GDM session).",
    )
    parser.add_argument(
        "--remove-gdm-user",
        action="store_true",
        help="Also remove the system 'gdm' user and group.",
    )
    parser.add_argument(
        "--purge",
        action="store_true",
        help="Full cleanup including removing the system 'gdm' user and group.",
    )
    parser.add_argument(
        "-y",
        "--yes",
        action="store_true",
        help="Do not prompt for confirmation.",
    )
    parser.add_argument(
        "--dry-run",
        action="store_true",
        help="Preview every action without modifying the system.",
    )
    args = parser.parse_args(argv)

    build_dir: Path | None = Path(args.build_dir).resolve() if args.build_dir else None
    if build_dir and not (build_dir / "build.ninja").is_file():
        build_dir = None

    if args.prefix:
        prefix = Path(args.prefix)
    elif build_dir:
        opts = read_build_options(build_dir)
        prefix = Path(opts.get("prefix", "/usr/local"))
    else:
        prefix = Path(read_config_prefix(REPO_ROOT) or "/usr/local")

    if prefix in {Path("/"), Path("/etc"), Path("/var")}:
        print(f"Refusing unsafe prefix: {prefix}", file=sys.stderr)
        return 1

    if not args.dry_run and os.geteuid() != 0:
        print("Run this script as root (for example with sudo) or pass --dry-run.", file=sys.stderr)
        return 1

    manifest_path = Path(args.manifest)
    if not manifest_path.is_file() and build_dir is None:
        print(
            f"Warning: manifest {manifest_path} not found and no configured build directory found.",
            file=sys.stderr,
        )

    if not args.dry_run and not args.yes:
        print(f"This will uninstall GNOME 2.10 from {prefix} and remove its OS integration.")
        if args.stop_gdm:
            print("WARNING: --stop-gdm is set; any active GDM session will be terminated.")
        try:
            reply = input("Continue? [y/N] ").strip().lower()
        except EOFError:
            reply = ""
        if reply not in {"y", "yes"}:
            print("Aborted.")
            return 1

    print(
        f"{'Dry-run uninstalling' if args.dry_run else 'Uninstalling'} GNOME 2.10 from {prefix}"
        + (f" (using {build_dir})" if build_dir else " (manifest mode, no build dir)")
    )

    counts = uninstall_gnome(
        prefix=prefix,
        build_dir=build_dir,
        manifest_path=manifest_path,
        init_system=args.init,
        keep_gdm=args.keep_gdm,
        stop_gdm=args.stop_gdm,
        remove_gdm_user=(args.remove_gdm_user or args.purge),
        dry_run=args.dry_run,
    )

    verb = "Would remove" if args.dry_run else "Removed"
    print(f"{verb} {counts['files']} files/symlinks and {counts['dirs']} directories.")
    if not args.dry_run and not args.keep_gdm and not args.stop_gdm:
        print("Note: GDM service was disabled if installed; if GDM is currently running, reboot or switch display managers.")
    print("Done.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
