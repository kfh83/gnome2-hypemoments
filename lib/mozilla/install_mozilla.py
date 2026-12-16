#!/usr/bin/env python3
"""Install the built Mozilla 1.7.13 tree into DESTDIR + prefix."""
import os
import pathlib
import shutil
import subprocess
import sys

obj_dir = pathlib.Path(sys.argv[1])
moz_libdir = sys.argv[2]
prefix = sys.argv[3]
env = os.environ.copy()
destdir = env.get("DESTDIR", "")
make_cmd = shutil.which("gmake") or "make"
cmd = [make_cmd, "install"]
if destdir:
    cmd.append(f"DESTDIR={destdir}")
subprocess.check_call(cmd, cwd=obj_dir, env=env)

installed_dir = pathlib.Path(destdir + moz_libdir) if destdir else pathlib.Path(moz_libdir)
icon_src = installed_dir / "chrome/icons/default/default.xpm"
if icon_src.exists():
    pixmaps_dir = pathlib.Path((destdir + prefix) if destdir else prefix) / "share/pixmaps"
    pixmaps_dir.mkdir(parents=True, exist_ok=True)
    shutil.copy2(icon_src, pixmaps_dir / "mozilla.xpm")

regxpcom = installed_dir / "regxpcom"
if not destdir and regxpcom.exists():
    reg_env = env.copy()
    ld_parts = [str(installed_dir), str(pathlib.Path(prefix) / "lib")]
    if env.get("LD_LIBRARY_PATH"):
        ld_parts.append(env["LD_LIBRARY_PATH"])
    reg_env["LD_LIBRARY_PATH"] = ":".join(ld_parts)
    reg_env["MOZILLA_FIVE_HOME"] = str(installed_dir)
    reg_env.pop("ASAN_OPTIONS", None)
    reg_env.pop("UBSAN_OPTIONS", None)
    reg_env.pop("DISPLAY", None)
    res = subprocess.run([str(regxpcom)], cwd=installed_dir, env=reg_env)
    compreg = installed_dir / "components/compreg.dat"
    if res.returncode != 0 and (not compreg.exists() or compreg.stat().st_size < 10000):
        raise subprocess.CalledProcessError(res.returncode, res.args)
