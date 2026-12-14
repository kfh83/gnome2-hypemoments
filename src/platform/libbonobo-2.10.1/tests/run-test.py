#!/usr/bin/env python3
"""Run a test with a private activation server, home directory and temporary directory."""
import argparse
import ctypes
import os
import pathlib
import signal
import subprocess
import sys
import tempfile
import time

PR_SET_CHILD_SUBREAPER = 36


def stop_leftovers():
	"""Stop the activation server and the components it started, which are now children of this process."""
	deadline = time.monotonic() + 10
	while time.monotonic() < deadline:
		try:
			while os.waitpid(-1, os.WNOHANG)[0]:
				pass
		except ChildProcessError:
			return
		for pid in pathlib.Path(f"/proc/self/task/{os.getpid()}/children").read_text().split():
			os.kill(int(pid), signal.SIGTERM)
		time.sleep(0.05)


def wait_for(path, process):
	while not (path.exists() and path.stat().st_size):
		if process.poll() is not None:
			raise RuntimeError(f"{process.args[0]} exited with {process.returncode} before it was ready")
		time.sleep(0.02)


def check_output(name, output, model):
	expected = pathlib.Path(model).read_text()
	if output == expected:
		return 0
	print(f"{name} printed\n{output}\ninstead of\n{expected}", file=sys.stderr)
	return 1


def main():
	parser = argparse.ArgumentParser(description=__doc__)
	parser.add_argument("program", type=os.path.abspath)
	parser.add_argument("--model", help="file with the output the program has to print")
	parser.add_argument("--server", type=os.path.abspath, help="program to start first")
	parser.add_argument("--server-model", help="file with the output the server has to print")
	parser.add_argument("--server-exits", action="store_true", help="the server has to exit by itself, with success")
	parser.add_argument("--ready-file", help="file that the server writes when it is ready")
	parser.add_argument("arguments", nargs="*", help="arguments for the program, after --")
	args = parser.parse_intermixed_args()

	# Meson stops a test that takes too long with SIGTERM. Exit normally then, so that the cleanup runs.
	signal.signal(signal.SIGTERM, lambda *_: sys.exit(1))
	ctypes.CDLL(None).prctl(PR_SET_CHILD_SUBREAPER, 1, 0, 0, 0)
	# Unix socket paths have a small length limit, so the directory stays directly under /tmp.
	with tempfile.TemporaryDirectory(prefix="bonobo-", dir="/tmp") as tmp:
		env = dict(os.environ, HOME=tmp, TMPDIR=tmp, USER="test")
		try:
			server = None
			if args.server:
				server = subprocess.Popen([args.server], cwd=tmp, env=env, text=True,
				                          stdout=subprocess.PIPE if args.server_model else None)
				if args.ready_file:
					wait_for(pathlib.Path(tmp, args.ready_file), server)
				else:
					time.sleep(1)

			program = subprocess.run([args.program, *args.arguments], cwd=tmp, env=env, text=True,
			                         stdout=subprocess.PIPE if args.model else None)
			result = program.returncode
			if args.model:
				result = result or check_output(args.program, program.stdout, args.model)
			if args.server_exits or args.server_model:
				output = server.communicate(timeout=30)[0]
				result = result or server.returncode
			if args.server_model:
				result = result or check_output(args.server, output, args.server_model)
			return result
		finally:
			stop_leftovers()


if __name__ == "__main__":
	sys.exit(main())
