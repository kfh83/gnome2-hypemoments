#!/usr/bin/env python3
"""Load installed GConf schemas into the system-wide defaults.

Usage: install_schemas.py <gconftool> <sysconfdir> <schema files> [--entries <file> <folder> ...]

Each entries file holds plain values. They go below the folder that follows it, such as /apps/panel, or to the
place the file itself names when the folder is "/".
"""

import argparse
import os
import subprocess


def main():
	parser = argparse.ArgumentParser()
	parser.add_argument("gconftool")
	parser.add_argument("sysconfdir")
	parser.add_argument("schemas", nargs="+")
	parser.add_argument("--entries", nargs=2, action="append", default=[])
	options = parser.parse_args()

	source = f"xml:merged:{options.sysconfdir}/gconf/gconf.xml.defaults"
	subprocess.run([options.gconftool, "--makefile-install-rule", *options.schemas], stdout=subprocess.DEVNULL,
	               env={**os.environ, "GCONF_CONFIG_SOURCE": source}, check=True)
	for entries, folder in options.entries:
		subprocess.run([options.gconftool, "--direct", f"--config-source={source}", "--load", entries]
		               + ([folder] if folder != "/" else []), check=True)


if __name__ == "__main__":
	main()
