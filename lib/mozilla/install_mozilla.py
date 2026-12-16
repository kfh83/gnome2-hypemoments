#!/usr/bin/env python3
"""Install the built Mozilla 1.7.13 tree into DESTDIR + prefix."""
import os
import pathlib
import subprocess
import sys

obj_dir = pathlib.Path(sys.argv[1])
env = os.environ.copy()
destdir = env.get("DESTDIR", "")
cmd = ["gmake", "install"]
if destdir:
    cmd.append(f"DESTDIR={destdir}")
subprocess.check_call(cmd, cwd=obj_dir, env=env)
