#!/usr/bin/env python3
"""Check that gnome-open starts the program set for an address.

Usage: check_open.py <gconftool-2> <gnome-open>
"""
import pathlib
import subprocess
import sys
import time


def main():
	gconftool, gnome_open = sys.argv[1:]
	home = pathlib.Path.home()
	output = home / "output"
	script = home / "handler"
	script.write_text(f"#!/bin/sh\necho \"$1\" > '{output}.part'\nmv '{output}.part' '{output}'\n")
	script.chmod(0o700)

	folder = "/desktop/gnome/url-handlers/test"
	for key, kind, value in (("command", "string", f"{script} %s"), ("enabled", "bool", "true"), ("needs_terminal", "bool", "false")):
		subprocess.run([gconftool, "--set", f"{folder}/{key}", "--type", kind, value], check=True)

	subprocess.run([gnome_open, "test:address"], check=True)
	for _ in range(500):
		if output.exists():
			break
		time.sleep(0.02)
	assert output.read_text() == "test:address\n"

	unknown = subprocess.run([gnome_open, "unknown:address"], stderr=subprocess.PIPE, text=True)
	assert unknown.returncode == 1 and "Error showing url" in unknown.stderr, unknown
	assert subprocess.run([gnome_open], stderr=subprocess.PIPE).returncode == 1


if __name__ == "__main__":
	main()
