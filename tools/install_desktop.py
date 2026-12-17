#!/usr/bin/env python3
"""Install GNOME 2.10 from a Meson build directory and integrate it with the host OS."""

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


def read_build_options(build_dir: Path) -> dict[str, str]:
    out = subprocess.check_output(
        ["meson", "introspect", "--buildoptions", str(build_dir)],
        text=True,
    )
    options = json.loads(out)
    values: dict[str, str] = {}
    for opt in options:
        name = opt.get("name")
        if name in {
            "prefix",
            "libdir",
            "sysconfdir",
            "datadir",
            "sbindir",
            "localstatedir",
            "init_system",
            "pam_distro",
        }:
            values[name] = str(opt.get("value", ""))
    return values


def resolve_path(prefix: Path, raw: str) -> Path:
    p = Path(raw)
    return p if p.is_absolute() else prefix / p


def find_admin_tool(name: str) -> str | None:
    search_path = os.environ.get("PATH", "") + ":/usr/sbin:/sbin:/usr/local/sbin"
    return shutil.which(name, path=search_path)


def run_cmd(cmd: list[str], dry_run: bool) -> None:
    print("  $ " + shlex.join(cmd))
    if not dry_run:
        subprocess.run(cmd, check=True)


def write_text_file(path: Path, content: str, dry_run: bool, mode: int = 0o644) -> None:
    print(f"  write {path}")
    if dry_run:
        return
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(content, encoding="utf-8")
    os.chmod(path, mode)


def copy_file(src: Path, dst: Path, dry_run: bool, mode: int | None = None) -> None:
    print(f"  copy {src} -> {dst}")
    if dry_run:
        return
    dst.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(src, dst)
    if mode is not None:
        os.chmod(dst, mode)


def ensure_symlink(target: Path, link_path: Path, dry_run: bool) -> None:
    print(f"  symlink {link_path} -> {target}")
    if dry_run:
        return
    link_path.parent.mkdir(parents=True, exist_ok=True)
    if link_path.is_symlink() or link_path.exists():
        link_path.unlink()
    link_path.symlink_to(target)


def configure_dynamic_linker(
    prefix: Path,
    libdir: Path,
    musl: bool,
    dry_run: bool,
    root: Path = Path("/"),
) -> None:
    if prefix == Path("/usr"):
        return

    if musl:
        arch = platform.machine()
        path_file = root / "etc" / f"ld-musl-{arch}.path"
        existing_lines: list[str] = []
        if path_file.is_file():
            existing_lines = [
                line.strip()
                for line in path_file.read_text(encoding="utf-8").splitlines()
                if line.strip()
            ]
        else:
            existing_lines = ["/lib", "/usr/local/lib", "/usr/lib"]
        if str(libdir) not in existing_lines:
            existing_lines.insert(0, str(libdir))
        write_text_file(path_file, "\n".join(existing_lines) + "\n", dry_run)
    else:
        conf_file = root / "etc/ld.so.conf.d/gnome-2.10.conf"
        write_text_file(conf_file, f"{libdir}\n", dry_run)
        if root == Path("/"):
            ldconfig = find_admin_tool("ldconfig") or "/sbin/ldconfig"
            run_cmd([ldconfig], dry_run)


def register_xsessions(datadir: Path, dry_run: bool, root: Path = Path("/")) -> None:
    if datadir in {Path("/usr/share"), Path("/usr/local/share")}:
        return

    xsession_src_dir = datadir / "xsessions"
    xsession_dst_dir = root / "usr/local/share/xsessions"
    for name in ("gnome-2.10.desktop", "gnome.desktop"):
        src = xsession_src_dir / name
        if dry_run or src.exists():
            ensure_symlink(src, xsession_dst_dir / name, dry_run)


def update_desktop_caches(datadir: Path, dry_run: bool, root: Path = Path("/")) -> None:
    import update_desktop_cache

    update_desktop_cache.update_applications_cache(datadir / "applications", dry_run=dry_run)
    update_desktop_cache.update_mime_cache(datadir / "mime", dry_run=dry_run)
    sys_apps = root / "usr/share/applications"
    if sys_apps != datadir / "applications" and sys_apps.is_dir() and not (sys_apps / "mimeinfo.cache").exists():
        update_desktop_cache.update_applications_cache(sys_apps, dry_run=dry_run)


def ensure_gdm_user(localstatedir: Path, dry_run: bool) -> None:
    try:
        import grp
        import pwd

        has_group = True
        try:
            grp.getgrnam("gdm")
        except KeyError:
            has_group = False

        has_user = True
        try:
            pwd.getpwnam("gdm")
        except KeyError:
            has_user = False
    except ImportError:
        has_group = False
        has_user = False

    nologin = "/sbin/nologin" if Path("/sbin/nologin").exists() else "/usr/sbin/nologin"
    if not Path(nologin).exists():
        nologin = "/bin/false"

    if not has_group:
        groupadd = find_admin_tool("groupadd")
        addgroup = find_admin_tool("addgroup")
        if groupadd:
            run_cmd([groupadd, "--system", "gdm"], dry_run)
        elif addgroup:
            run_cmd([addgroup, "-S", "gdm"], dry_run)
        elif not dry_run:
            raise RuntimeError("Neither groupadd nor addgroup was found; install shadow or busybox.")

    if not has_user:
        useradd = find_admin_tool("useradd")
        adduser = find_admin_tool("adduser")
        if useradd:
            run_cmd(
                [
                    useradd,
                    "--system",
                    "--gid",
                    "gdm",
                    "--home-dir",
                    str(localstatedir / "gdm"),
                    "--shell",
                    nologin,
                    "--comment",
                    "GNOME Display Manager",
                    "gdm",
                ],
                dry_run,
            )
        elif adduser:
            run_cmd(
                [
                    adduser,
                    "-S",
                    "-D",
                    "-H",
                    "-G",
                    "gdm",
                    "-h",
                    str(localstatedir / "gdm"),
                    "-s",
                    nologin,
                    "gdm",
                ],
                dry_run,
            )
        elif not dry_run:
            raise RuntimeError("Neither useradd nor adduser was found; install shadow or busybox.")

    authdir = localstatedir / "gdm"
    logdir = localstatedir / "log/gdm"
    print(f"  prepare {authdir} (1770 root:gdm) and {logdir} (0755 gdm:gdm)")
    if not dry_run:
        authdir.mkdir(parents=True, exist_ok=True)
        logdir.mkdir(parents=True, exist_ok=True)
        shutil.chown(authdir, user="root", group="gdm")
        os.chmod(authdir, 0o1770)
        shutil.chown(logdir, user="gdm", group="gdm")
        os.chmod(logdir, 0o755)


def install_gdm_service(
    init_system: str,
    prefix: Path,
    sysconfdir: Path,
    dry_run: bool,
    root: Path = Path("/"),
) -> None:
    pam_src_dir = sysconfdir / "pam.d"
    pam_dst_dir = root / "etc/pam.d"
    if pam_src_dir != pam_dst_dir:
        for name in ("gdm", "gdm-autologin"):
            src = pam_src_dir / name
            if dry_run or src.exists():
                copy_file(src, pam_dst_dir / name, dry_run, mode=0o644)

    if init_system == "systemd":
        src = prefix / "lib/systemd/system/gdm.service"
        dst = root / "etc/systemd/system/gdm.service"
        if src != dst:
            copy_file(src, dst, dry_run, mode=0o644)
        if root == Path("/"):
            systemctl = find_admin_tool("systemctl") or "systemctl"
            if Path("/run/systemd/system").is_dir():
                run_cmd([systemctl, "daemon-reload"], dry_run)
            run_cmd([systemctl, "enable", "-f", "gdm.service"], dry_run)
    elif init_system == "sysvinit":
        src = sysconfdir / "init.d/gdm"
        dst = root / "etc/init.d/gdm"
        if src != dst:
            copy_file(src, dst, dry_run, mode=0o755)
        update_rc = find_admin_tool("update-rc.d")
        if root == Path("/") and update_rc:
            run_cmd([update_rc, "gdm", "defaults"], dry_run)
    elif init_system == "runit":
        src_dir = sysconfdir / "sv/gdm"
        dst_dir = root / "etc/sv/gdm"
        if src_dir != dst_dir:
            for name in ("run", "finish"):
                src = src_dir / name
                if dry_run or src.exists():
                    copy_file(src, dst_dir / name, dry_run, mode=0o755)
        # Void uses /var/service (or /etc/runit/runsvdir/default in chroots); Devuan runit uses /etc/service.
        if (root / "var/service").is_dir():
            service_link = root / "var/service/gdm"
        elif (root / "etc/runit/runsvdir/default").is_dir():
            service_link = root / "etc/runit/runsvdir/default/gdm"
        else:
            service_link = root / "etc/service/gdm"
        ensure_symlink(dst_dir, service_link, dry_run)
    elif init_system == "openrc":
        src = sysconfdir / "init.d/gdm"
        dst = root / "etc/init.d/gdm"
        if src != dst:
            copy_file(src, dst, dry_run, mode=0o755)
        rc_update = find_admin_tool("rc-update")
        if root == Path("/") and rc_update:
            run_cmd([rc_update, "add", "gdm", "default"], dry_run)
    elif init_system == "none":
        print("  init_system is 'none'; skipping service installation.")
    else:
        raise ValueError(f"Unsupported init system: {init_system}")


def write_install_manifest(build_dir: Path, datadir: Path, dry_run: bool) -> None:
    log_path = build_dir / "meson-logs" / "install-log.txt"
    manifest_path = datadir / "gnome-2.10" / "installed-files.txt"
    if dry_run:
        print(f"  write {manifest_path}")
        return
    if not log_path.is_file():
        return
    entries: list[str] = []
    seen: set[str] = set()
    for raw in log_path.read_text(encoding="utf-8", errors="replace").splitlines():
        line = raw.strip()
        if not line or line.startswith("#") or not line.startswith("/"):
            continue
        if line not in seen:
            seen.add(line)
            entries.append(line)
    if entries:
        write_text_file(manifest_path, "\n".join(entries) + "\n", dry_run=False)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        description="Install GNOME 2.10 from a Meson build directory and configure system integration."
    )
    parser.add_argument(
        "-C",
        "--build-dir",
        default="build",
        help="Path to the Meson build directory (default: build).",
    )
    parser.add_argument(
        "--init",
        choices=["auto", "systemd", "sysvinit", "runit", "openrc", "none"],
        default=None,
        help="Override the init system used when enabling GDM.",
    )
    parser.add_argument(
        "--enable-gdm",
        action="store_true",
        help="Create the gdm user, copy PAM files into /etc/pam.d, and enable the GDM service.",
    )
    parser.add_argument(
        "--only-changed",
        action="store_true",
        help="Pass --only-changed to meson install.",
    )
    parser.add_argument(
        "--skip-mozilla",
        action="store_true",
        help="Pass --skip-subprojects mozilla to meson install.",
    )
    parser.add_argument(
        "--dry-run",
        action="store_true",
        help="Print every action without modifying the system.",
    )
    args = parser.parse_args(argv)

    build_dir = Path(args.build_dir).resolve()
    if not (build_dir / "build.ninja").is_file():
        print(f"Build directory not configured: {build_dir}", file=sys.stderr)
        return 1

    if not args.dry_run and os.geteuid() != 0:
        print("Run this script as root (for example with sudo) or pass --dry-run.", file=sys.stderr)
        return 1

    opts = read_build_options(build_dir)
    prefix = Path(opts.get("prefix", "/usr/local"))
    libdir = resolve_path(prefix, opts.get("libdir", "lib"))
    sysconfdir = resolve_path(prefix, opts.get("sysconfdir", "etc"))
    datadir = resolve_path(prefix, opts.get("datadir", "share"))
    localstatedir = resolve_path(prefix, opts.get("localstatedir", "var"))

    init_system = args.init or opts.get("init_system", "auto")
    if init_system in {"auto", "all"}:
        init_system = detect_init_system()

    musl = is_musl_system()
    print(f"Installing GNOME 2.10 from {build_dir} into {prefix} (init={init_system}, musl={musl})")

    install_cmd = ["meson", "install", "-C", str(build_dir), "--no-rebuild"]
    if args.only_changed:
        install_cmd.append("--only-changed")
    if args.skip_mozilla:
        install_cmd.extend(["--skip-subprojects", "mozilla"])
    run_cmd(install_cmd, args.dry_run)
    write_install_manifest(build_dir, datadir, dry_run=args.dry_run)

    configure_dynamic_linker(prefix, libdir, musl=musl, dry_run=args.dry_run)
    register_xsessions(datadir, dry_run=args.dry_run)
    update_desktop_caches(datadir, dry_run=args.dry_run)

    if args.enable_gdm:
        ensure_gdm_user(localstatedir, dry_run=args.dry_run)
        install_gdm_service(init_system, prefix, sysconfdir, dry_run=args.dry_run)

    print("Done.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
