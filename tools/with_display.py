#!/usr/bin/env python3
"""Run a command on an X display of its own and return its exit status.

Usage: with_display.py <command> [arguments]
"""
import os
import signal
import subprocess
import sys


def main():
	# Being stopped from outside, such as by a test's time limit, has to end the display and the command too.
	signal.signal(signal.SIGTERM, lambda number, frame: sys.exit(128 + number))
	command = None
	read_end, write_end = os.pipe()
	# The server picks a free display and writes its number once it accepts clients.
	server = subprocess.Popen(["Xvfb", "-displayfd", str(write_end), "-screen", "0", "1024x768x24", "-nolisten", "tcp"],
	                          pass_fds=[write_end], stdin=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
	os.close(write_end)
	try:
		with os.fdopen(read_end) as pipe:
			display = pipe.readline().strip()
		if not display:
			sys.exit("[!] Xvfb didn't start. Install xvfb.")

		# The user's theme and GTK modules would change the results, and the programs must not join the user's session.
		environment = os.environ | {"DISPLAY": f":{display}", "NO_AT_BRIDGE": "1", "GTK2_RC_FILES": ""}
		for name in ("GTK_MODULES", "ICEAUTHORITY", "SESSION_MANAGER"):
			environment.pop(name, None)
		command = subprocess.Popen(sys.argv[1:], env=environment)
		return command.wait()
	finally:
		if command and command.poll() is None:
			command.kill()
			command.wait()
		server.terminate()
		server.wait()


if __name__ == "__main__":
	sys.exit(main())
