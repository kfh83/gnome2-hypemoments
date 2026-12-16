#!/usr/bin/env python3
"""Hands-on verification of an installed GNOME 2.10 desktop.

Checks system runtime integration (Xorg, input drivers, fonts, dynamic linker,
GDM PAM stack and init service, MIME associations, GConf schemas) and runs live
GUI smoke tests under Xvfb.
"""

from __future__ import annotations

import argparse
import ctypes
import glob
import grp
import os
import pwd
import shutil
import signal
import subprocess
import sys
import tempfile
import time
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parent.parent


class CheckReport:
    def __init__(self) -> None:
        self.passed: list[str] = []
        self.failed: list[str] = []
        self.warnings: list[str] = []

    def ok(self, name: str, detail: str = "") -> None:
        self.passed.append(name)
        suffix = f" ({detail})" if detail else ""
        print(f"  [PASS] {name}{suffix}")

    def fail(self, name: str, detail: str) -> None:
        self.failed.append(f"{name}: {detail}")
        print(f"  [FAIL] {name}: {detail}")

    def warn(self, name: str, detail: str) -> None:
        self.warnings.append(f"{name}: {detail}")
        print(f"  [WARN] {name}: {detail}")


def find_pam_file(name: str) -> Path | None:
    for base in (Path("/etc/pam.d"), Path("/usr/lib/pam.d"), Path("/lib/pam.d")):
        candidate = base / name
        if candidate.is_file():
            return candidate
    return None


def find_pam_module(module: str) -> Path | None:
    if os.path.isabs(module):
        p = Path(module)
        return p if p.is_file() else None
    patterns = [
        f"/lib/security/{module}",
        f"/lib64/security/{module}",
        f"/usr/lib/security/{module}",
        f"/usr/lib64/security/{module}",
        f"/lib/*/security/{module}",
        f"/usr/lib/*/security/{module}",
    ]
    for pat in patterns:
        matches = glob.glob(pat)
        if matches:
            return Path(matches[0])
    return None


def validate_pam_stack(service_name: str, report: CheckReport, visited: set[str] | None = None) -> None:
    if visited is None:
        visited = set()
    if service_name in visited:
        return
    visited.add(service_name)

    pam_file = find_pam_file(service_name)
    if pam_file is None:
        report.fail(f"PAM:{service_name}", f"/etc/pam.d/{service_name} not found")
        return

    errors: list[str] = []
    for lineno, raw in enumerate(pam_file.read_text(encoding="utf-8", errors="replace").splitlines(), 1):
        line = raw.strip()
        if not line or line.startswith("#"):
            continue
        if line.startswith("@include"):
            parts = line.split()
            if len(parts) >= 2:
                inc = parts[1]
                if find_pam_file(inc) is None:
                    errors.append(f"{pam_file}:{lineno}: missing @include target '{inc}'")
                else:
                    validate_pam_stack(inc, report, visited)
            continue

        parts = line.split()
        if len(parts) < 3:
            continue
        ptype, control, target = parts[0], parts[1], parts[2]
        optional_missing = ptype.startswith("-")
        if control in {"include", "substack"}:
            if find_pam_file(target) is None:
                if not optional_missing:
                    errors.append(f"{pam_file}:{lineno}: missing {control} target '{target}'")
            else:
                validate_pam_stack(target, report, visited)
        elif target.endswith(".so"):
            if find_pam_module(target) is None:
                if not optional_missing and control not in {"optional"}:
                    errors.append(f"{pam_file}:{lineno}: missing PAM module '{target}'")

    if errors:
        report.fail(f"PAM:{service_name}", "; ".join(errors))
    else:
        report.ok(f"PAM:{service_name}", str(pam_file))


def check_xorg_and_fonts(report: CheckReport) -> None:
    xorg = shutil.which("Xorg")
    if xorg:
        report.ok("Xorg", xorg)
    else:
        report.fail("Xorg", "Xorg binary not found in PATH")

    input_drivers = (
        glob.glob("/usr/lib/xorg/modules/input/*_drv.so")
        + glob.glob("/usr/lib64/xorg/modules/input/*_drv.so")
        + glob.glob("/usr/lib/*/xorg/modules/input/*_drv.so")
    )
    if input_drivers:
        names = ", ".join(sorted({Path(p).name for p in input_drivers}))
        report.ok("Xorg input drivers", names)
    else:
        report.fail("Xorg input drivers", "no *_drv.so input drivers found under xorg/modules/input")

    for tool in ("xauth", "xrdb", "xmodmap", "setxkbmap"):
        found = shutil.which(tool)
        if found:
            report.ok(f"X11 tool:{tool}", found)
        else:
            report.fail(f"X11 tool:{tool}", f"{tool} not found in PATH")

    fc_match = shutil.which("fc-match")
    if fc_match:
        res = subprocess.run([fc_match, "sans"], capture_output=True, text=True)
        out = res.stdout.strip()
        if res.returncode == 0 and out:
            report.ok("Fontconfig default sans", out)
        else:
            report.fail("Fontconfig default sans", f"fc-match sans failed: {res.stderr.strip()}")
    else:
        report.warn("Fontconfig", "fc-match not found")


def check_ldd(prefix: Path, report: CheckReport) -> None:
    ldd = shutil.which("ldd")
    if not ldd:
        report.warn("ldd", "ldd not available")
        return

    candidates = [
        prefix / "bin/gnome-session",
        prefix / "bin/gnome-panel",
        prefix / "bin/metacity",
        prefix / "bin/nautilus",
        prefix / "bin/gedit",
        prefix / "bin/eog",
        prefix / "bin/gnome-terminal",
        prefix / "bin/gconftool-2",
        prefix / "sbin/gdm-binary",
        prefix / "libexec/clock-applet",
        prefix / "libexec/gnome-polkit-agent",
        prefix / "libexec/gdmlogin",
        prefix / "libexec/gdmgreeter",
    ]
    checked = 0
    broken: list[str] = []
    for binary in candidates:
        if not binary.is_file():
            continue
        checked += 1
        res = subprocess.run([ldd, str(binary)], capture_output=True, text=True)
        combined = res.stdout + "\n" + res.stderr
        for line in combined.splitlines():
            if "not found" in line or "Error relocating" in line:
                broken.append(f"{binary.name}: {line.strip()}")
    if checked == 0:
        report.fail("Dynamic linker (ldd)", f"no installed binaries found under {prefix}")
    elif broken:
        report.fail("Dynamic linker (ldd)", "; ".join(broken[:5]))
    else:
        report.ok("Dynamic linker (ldd)", f"{checked} binaries resolved cleanly")


def check_gdm_integration(prefix: Path, init_system: str, report: CheckReport) -> None:
    try:
        pwd.getpwnam("gdm")
        grp.getgrnam("gdm")
        report.ok("GDM user/group", "gdm:gdm exists")
    except KeyError as exc:
        report.fail("GDM user/group", f"missing {exc}")

    validate_pam_stack("gdm", report)
    validate_pam_stack("gdm-autologin", report)

    xsession = prefix / "etc/gdm/Xsession"
    if xsession.is_file() and os.access(xsession, os.X_OK):
        report.ok("GDM Xsession", str(xsession))
    else:
        report.fail("GDM Xsession", f"{xsession} missing or not executable")

    if init_system == "systemd":
        dm_link = Path("/etc/systemd/system/display-manager.service")
        unit = prefix / "lib/systemd/system/gdm.service"
        if unit.is_file() and (dm_link.exists() or dm_link.is_symlink()):
            report.ok("GDM systemd unit", f"{dm_link} -> {os.readlink(dm_link) if dm_link.is_symlink() else dm_link}")
        else:
            report.fail("GDM systemd unit", f"unit={unit.exists()}, display-manager.service={dm_link.exists()}")
    elif init_system == "runit":
        run_script = Path("/etc/sv/gdm/run")
        enabled = (
            Path("/var/service/gdm").is_symlink()
            or Path("/etc/service/gdm").is_symlink()
            or Path("/etc/runit/runsvdir/default/gdm").is_symlink()
        )
        if run_script.is_file() and os.access(run_script, os.X_OK) and enabled:
            report.ok("GDM runit service", str(run_script))
        else:
            report.fail("GDM runit service", f"run={run_script.exists()}, enabled={enabled}")
    elif init_system == "openrc":
        script = Path("/etc/init.d/gdm")
        if script.is_file() and os.access(script, os.X_OK):
            report.ok("GDM OpenRC service", str(script))
        else:
            report.fail("GDM OpenRC service", f"{script} missing or not executable")
    elif init_system == "sysvinit":
        script = Path("/etc/init.d/gdm")
        if script.is_file() and os.access(script, os.X_OK):
            report.ok("GDM sysvinit script", str(script))
        else:
            report.fail("GDM sysvinit script", f"{script} missing or not executable")


def find_libgnomevfs(prefix: Path) -> Path | None:
    for pattern in (
        str(prefix / "lib/libgnomevfs-2.so.0"),
        str(prefix / "lib64/libgnomevfs-2.so.0"),
        str(prefix / "lib/*/libgnomevfs-2.so.0"),
    ):
        matches = glob.glob(pattern)
        if matches:
            return Path(matches[0])
    return None


def check_bonobo_servers(prefix: Path, report: CheckReport) -> None:
    server_files: list[Path] = []
    for pattern in (
        str(prefix / "lib/bonobo/servers/*.server"),
        str(prefix / "lib64/bonobo/servers/*.server"),
        str(prefix / "lib/*/bonobo/servers/*.server"),
    ):
        server_files.extend(Path(p) for p in sorted(glob.glob(pattern)))
    if not server_files:
        report.warn("Bonobo .server files", f"no .server files found under {prefix}")
        return
    unmerged = [
        sf.name
        for sf in server_files
        if "_value=" in sf.read_text(encoding="utf-8", errors="replace")
    ]
    if unmerged:
        report.fail("Bonobo .server files", f"unmerged _value= in: {', '.join(unmerged)}")
    else:
        report.ok("Bonobo .server files", f"{len(server_files)} files merged cleanly")


def check_mime_and_gconf(prefix: Path, report: CheckReport) -> None:
    cache = prefix / "share/applications/mimeinfo.cache"
    if cache.is_file() and cache.stat().st_size > 0:
        report.ok("mimeinfo.cache", str(cache))
    else:
        report.fail("mimeinfo.cache", f"{cache} missing or empty")

    libvfs = find_libgnomevfs(prefix)
    if libvfs is None:
        report.fail("gnome-vfs MIME lookup", f"libgnomevfs-2.so.0 not found under {prefix}")
    else:
        expected: dict[str, str] = {}
        apps_dir = prefix / "share/applications"
        if (apps_dir / "gedit.desktop").is_file():
            expected["text/plain"] = "gedit.desktop"
        if (apps_dir / "eog.desktop").is_file():
            expected["image/png"] = "eog.desktop"
        if (apps_dir / "gpdf.desktop").is_file():
            expected["application/pdf"] = "gpdf.desktop"
        if (apps_dir / "file-roller.desktop").is_file():
            expected["application/zip"] = "file-roller.desktop"
        if (apps_dir / "totem.desktop").is_file():
            expected["video/mp4"] = "totem.desktop"

        if expected:
            env = os.environ.copy()
            xdg_data = env.get("XDG_DATA_DIRS", "/usr/local/share:/usr/share")
            prefix_share = str(prefix / "share")
            if prefix_share not in xdg_data.split(":"):
                env["XDG_DATA_DIRS"] = f"{prefix_share}:{xdg_data}"
            code = f"""
import ctypes, json, sys
vfs = ctypes.CDLL({str(libvfs)!r})
vfs.gnome_vfs_init.restype = ctypes.c_int
assert vfs.gnome_vfs_init()
vfs.gnome_vfs_mime_get_default_application.argtypes = [ctypes.c_char_p]
vfs.gnome_vfs_mime_get_default_application.restype = ctypes.c_void_p
vfs.gnome_vfs_mime_application_get_desktop_id.argtypes = [ctypes.c_void_p]
vfs.gnome_vfs_mime_application_get_desktop_id.restype = ctypes.c_char_p
res = {{}}
for mt in {list(expected.keys())!r}:
    app = vfs.gnome_vfs_mime_get_default_application(mt.encode())
    res[mt] = vfs.gnome_vfs_mime_application_get_desktop_id(app).decode() if app else None
print(json.dumps(res))
"""
            res = subprocess.run([sys.executable, "-c", code], env=env, capture_output=True, text=True)
            if res.returncode != 0:
                report.fail("gnome-vfs MIME lookup", res.stderr.strip() or f"exit {res.returncode}")
            else:
                import json

                got = json.loads(res.stdout.strip().splitlines()[-1])
                bad = [f"{mt}={got.get(mt)} (want {want})" for mt, want in expected.items() if got.get(mt) != want]
                if bad:
                    report.fail("gnome-vfs MIME lookup", ", ".join(bad))
                else:
                    report.ok("gnome-vfs MIME lookup", f"{len(expected)} MIME defaults verified")

    gconftool = prefix / "bin/gconftool-2"
    if gconftool.is_file():
        res = subprocess.run(
            [str(gconftool), "--get", "/schemas/apps/panel/general/toplevel_id_list"],
            capture_output=True,
            text=True,
        )
        if res.returncode == 0 and "Type:" in res.stdout:
            report.ok("GConf default schemas", "panel schema installed")
        else:
            # Try a platform schema in case gnome-panel wasn't selected
            res2 = subprocess.run(
                [str(gconftool), "--get", "/schemas/desktop/gnome/interface/font_name"],
                capture_output=True,
                text=True,
            )
            if res2.returncode == 0 and "Type:" in res2.stdout:
                report.ok("GConf default schemas", "libgnome schema installed")
            else:
                report.fail("GConf default schemas", res.stderr.strip() or res2.stderr.strip() or "missing schemas")


def run_gui_close_test(app_cmd: list[str], name: str, env: dict[str, str], report: CheckReport) -> None:
    script = f"""
import ctypes, os, signal, subprocess, sys, time

proc = subprocess.Popen({app_cmd!r})
time.sleep(2.0)
if proc.poll() is not None:
    print(f"exited early with code {{proc.returncode}}", file=sys.stderr)
    sys.exit(2)

x11 = ctypes.CDLL("libX11.so.6")
x11.XOpenDisplay.restype = ctypes.c_void_p
d = x11.XOpenDisplay(None)
assert d, "cannot open X display"
x11.XDefaultRootWindow.argtypes = [ctypes.c_void_p]
x11.XDefaultRootWindow.restype = ctypes.c_ulong
root = x11.XDefaultRootWindow(d)
rw = ctypes.c_ulong()
pw = ctypes.c_ulong()
children = ctypes.POINTER(ctypes.c_ulong)()
nchildren = ctypes.c_uint()
x11.XQueryTree.argtypes = [
    ctypes.c_void_p, ctypes.c_ulong,
    ctypes.POINTER(ctypes.c_ulong), ctypes.POINTER(ctypes.c_ulong),
    ctypes.POINTER(ctypes.POINTER(ctypes.c_ulong)), ctypes.POINTER(ctypes.c_uint),
]
x11.XQueryTree(d, root, ctypes.byref(rw), ctypes.byref(pw), ctypes.byref(children), ctypes.byref(nchildren))
if nchildren.value == 0:
    proc.kill()
    print("no X11 window created", file=sys.stderr)
    sys.exit(3)

x11.XInternAtom.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_int]
x11.XInternAtom.restype = ctypes.c_ulong
wm_proto = x11.XInternAtom(d, b"WM_PROTOCOLS", 0)
wm_del = x11.XInternAtom(d, b"WM_DELETE_WINDOW", 0)

class XClientMessageEvent(ctypes.Structure):
    _fields_ = [
        ("type", ctypes.c_int), ("serial", ctypes.c_ulong), ("send_event", ctypes.c_int),
        ("display", ctypes.c_void_p), ("window", ctypes.c_ulong),
        ("message_type", ctypes.c_ulong), ("format", ctypes.c_int), ("l", ctypes.c_long * 5),
    ]

x11.XSendEvent.argtypes = [ctypes.c_void_p, ctypes.c_ulong, ctypes.c_int, ctypes.c_long, ctypes.c_void_p]
x11.XSendEvent.restype = ctypes.c_int
x11.XFlush.argtypes = [ctypes.c_void_p]
x11.XCloseDisplay.argtypes = [ctypes.c_void_p]

for i in range(nchildren.value):
    ev = XClientMessageEvent()
    ev.type = 33
    ev.window = children[i]
    ev.message_type = wm_proto
    ev.format = 32
    ev.l[0] = wm_del
    x11.XSendEvent(d, children[i], 0, 0, ctypes.byref(ev))
x11.XFlush(d)
x11.XCloseDisplay(d)

try:
    rc = proc.wait(timeout=4.0)
except subprocess.TimeoutExpired:
    proc.kill()
    print("froze on WM_DELETE_WINDOW", file=sys.stderr)
    sys.exit(4)

if rc != 0:
    print(f"non-zero exit {{rc}}", file=sys.stderr)
    sys.exit(5)
"""
    with_display = REPO_ROOT / "tools/with_display.py"
    cmd = [sys.executable, str(with_display), sys.executable, "-c", script]
    if shutil.which("dbus-run-session"):
        cmd = ["dbus-run-session", "--", *cmd]
    res = subprocess.run(cmd, env=env, capture_output=True, text=True, timeout=30)
    if res.returncode == 0:
        report.ok(f"GUI smoke:{name}", "launched and closed cleanly on WM_DELETE_WINDOW")
    else:
        lines = [ln for ln in (res.stderr + "\n" + res.stdout).splitlines() if ln.strip()]
        detail = " | ".join(lines[-3:]) if lines else f"exit {res.returncode}"
        report.fail(f"GUI smoke:{name}", detail)


def check_gui_smoke(prefix: Path, report: CheckReport) -> None:
    if not shutil.which("Xvfb"):
        report.warn("GUI smoke", "Xvfb not found")
        return

    with tempfile.TemporaryDirectory(prefix="gnome-verify-home-") as tmpdir:
        tmp = Path(tmpdir)
        env = os.environ.copy()
        env["HOME"] = str(tmp)
        env["XDG_RUNTIME_DIR"] = str(tmp / "runtime")
        (tmp / "runtime").mkdir(mode=0o700)
        env["PATH"] = f"{prefix / 'bin'}:{prefix / 'sbin'}:{env.get('PATH', '')}"
        env["XDG_DATA_DIRS"] = f"{prefix / 'share'}:/usr/local/share:/usr/share"
        env["XDG_CONFIG_DIRS"] = f"{prefix / 'etc/xdg'}:/etc/xdg"

        # Tiny valid 1x1 PNG
        sample_png = tmp / "test.png"
        sample_png.write_bytes(
            b"\x89PNG\r\n\x1a\n\x00\x00\x00\rIHDR\x00\x00\x00\x01\x00\x00\x00\x01"
            b"\x08\x02\x00\x00\x00\x90wS\xde\x00\x00\x00\x0cIDATx\x9cc\xf8\xcf\xc0"
            b"\x00\x00\x03\x01\x01\x00\x18\xdd\x8d\xb0\x00\x00\x00\x00IEND\xaeB`\x82"
        )
        sample_txt = tmp / "test.txt"
        sample_txt.write_text("hello gnome 2.10\n", encoding="utf-8")

        eog = prefix / "bin/eog"
        if eog.is_file():
            run_gui_close_test([str(eog), str(sample_png)], "eog", env, report)

        gedit = prefix / "bin/gedit"
        if gedit.is_file():
            run_gui_close_test([str(gedit), str(sample_txt)], "gedit", env, report)

        gterm = prefix / "bin/gnome-terminal"
        if gterm.is_file():
            run_gui_close_test([str(gterm), "--disable-factory"], "gnome-terminal", env, report)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--prefix", default="/usr/local", help="Installed prefix (default: /usr/local).")
    parser.add_argument(
        "--init",
        default="auto",
        choices=["auto", "systemd", "runit", "openrc", "sysvinit", "none"],
        help="Init system to verify for GDM (default: auto).",
    )
    parser.add_argument("--skip-gui", action="store_true", help="Skip live Xvfb GUI smoke tests.")
    args = parser.parse_args(argv)

    prefix = Path(args.prefix)
    init_system = args.init
    if init_system == "auto":
        sys.path.insert(0, str(REPO_ROOT / "tools"))
        import install_desktop

        init_system = install_desktop.detect_init_system()

    print(f"Verifying GNOME 2.10 installation in {prefix} (init={init_system}):")
    report = CheckReport()
    check_ldd(prefix, report)
    check_xorg_and_fonts(report)
    check_gdm_integration(prefix, init_system, report)
    check_bonobo_servers(prefix, report)
    check_mime_and_gconf(prefix, report)
    if not args.skip_gui:
        check_gui_smoke(prefix, report)

    print()
    print(f"Summary: {len(report.passed)} passed, {len(report.failed)} failed, {len(report.warnings)} warnings")
    return 1 if report.failed else 0


if __name__ == "__main__":
    raise SystemExit(main())
