#!/usr/bin/env python3
"""Run a program with TEST_FOLDER set to a temporary folder."""
import os
import subprocess
import sys
import tempfile

with tempfile.TemporaryDirectory(prefix="session-", dir="/tmp") as folder:
	sys.exit(subprocess.run(sys.argv[1:], env=os.environ | {"TEST_FOLDER": folder}).returncode)
