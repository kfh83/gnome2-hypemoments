#!/usr/bin/env python3
"""Install the built Mozilla 1.7.13 tree into DESTDIR + prefix."""
import os
import pathlib
import subprocess
import sys

obj_dir = pathlib.Path(sys.argv[1])
moz_libdir = sys.argv[2]
env = os.environ.copy()
destdir = env.get("DESTDIR", "")
cmd = ["gmake", "install"]
if destdir:
    cmd.append(f"DESTDIR={destdir}")
subprocess.check_call(cmd, cwd=obj_dir, env=env)

installed_dir = pathlib.Path(destdir + moz_libdir) if destdir else pathlib.Path(moz_libdir)
regxpcom = installed_dir / "regxpcom"
if regxpcom.exists():
    reg_env = env.copy()
    reg_env["LD_LIBRARY_PATH"] = str(installed_dir)
    reg_env["MOZILLA_FIVE_HOME"] = str(installed_dir)
    reg_env.pop("ASAN_OPTIONS", None)
    reg_env.pop("UBSAN_OPTIONS", None)
    reg_env.pop("DISPLAY", None)
    res = subprocess.run([str(regxpcom)], cwd=installed_dir, env=reg_env)
    compreg = installed_dir / "components/compreg.dat"
    if res.returncode != 0 and (not compreg.exists() or compreg.stat().st_size < 10000):
        raise subprocess.CalledProcessError(res.returncode, res.args)
