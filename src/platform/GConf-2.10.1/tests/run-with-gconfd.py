#!/usr/bin/env python3
"""Run a program against a private gconfd with its own home and temporary directories."""
import argparse
import os
import pathlib
import subprocess
import sys
import tempfile


def main():
	parser = argparse.ArgumentParser(description=__doc__)
	parser.add_argument("gconfd")
	parser.add_argument("gconftool")
	parser.add_argument("command", nargs=argparse.REMAINDER, help="{tmp} stands for the private directory")
	args = parser.parse_args()

	# Unix socket paths have a small length limit, so the directory stays directly under /tmp.
	with tempfile.TemporaryDirectory(prefix="gconf-", dir="/tmp") as tmp:
		for name in ("home", "tmp"):
			pathlib.Path(tmp, name).mkdir(mode=0o700)
		env = dict(os.environ, HOME=f"{tmp}/home", TMPDIR=f"{tmp}/tmp", GCONF_DEBUG_OUTPUT="1")
		# These would lead programs to the user's own files.
		for name in ("XDG_CACHE_HOME", "XDG_CONFIG_HOME", "XDG_DATA_HOME", "XDG_STATE_HOME"):
			env.pop(name, None)
		# The backends are in the build folder next to the daemon's.
		env["GCONF_BACKEND_DIR"] = str(pathlib.Path(args.gconfd).resolve().parent.parent / "backends")

		# Leave out the settings that an installed desktop adds.
		path = pathlib.Path(tmp, "path")
		path.write_text("xml:readwrite:$(HOME)/.gconf\n")
		env["GCONF_DEFAULT_SOURCE_PATH"] = str(path)

		# gconfd writes one byte to this pipe once it accepts calls.
		ready, notify = os.pipe()
		with open(f"{tmp}/gconfd.log", "w") as log:
			daemon = subprocess.Popen([args.gconfd, str(notify)], env=env, pass_fds=[notify], stdout=log, stderr=log)
		os.close(notify)
		started = os.read(ready, 1) != b""
		result = 1
		try:
			if started:
				command = [part.replace("{tmp}", tmp) for part in args.command]
				result = subprocess.run(command, env=env).returncode
				subprocess.run([args.gconftool, "--shutdown"], env=env, timeout=20)
			status = daemon.wait(timeout=20)
		except subprocess.TimeoutExpired:
			daemon.kill()
			status = daemon.wait()

		if not started or result or status:
			print(f"gconfd exited with {status}, its log follows", file=sys.stderr)
			print(pathlib.Path(tmp, "gconfd.log").read_text(errors="replace"), file=sys.stderr)
		return result or status


if __name__ == "__main__":
	sys.exit(main())
