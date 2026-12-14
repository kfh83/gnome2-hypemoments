#!/usr/bin/env python3
"""Run a program with a private system bus that has no services."""
import os
import pathlib
import subprocess
import sys
import tempfile

CONFIG = """<!DOCTYPE busconfig PUBLIC "-//freedesktop//DTD D-Bus Bus Configuration 1.0//EN"
 "http://www.freedesktop.org/standards/dbus/1.0/busconfig.dtd">
<busconfig>
  <listen>unix:path={directory}/bus</listen>
  <policy context="default">
    <allow send_destination="*" eavesdrop="true"/>
    <allow eavesdrop="true"/>
    <allow own="*"/>
  </policy>
</busconfig>
"""

with tempfile.TemporaryDirectory(prefix="bus-", dir="/tmp") as directory:
	config = pathlib.Path(directory, "bus.conf")
	config.write_text(CONFIG.format(directory=directory))
	bus = subprocess.Popen(["dbus-daemon", f"--config-file={config}", "--nofork", "--print-address"],
	                       stdout=subprocess.PIPE, text=True)
	try:
		address = bus.stdout.readline().strip()
		result = subprocess.run(sys.argv[1:], env=dict(os.environ, DBUS_SYSTEM_BUS_ADDRESS=address)).returncode
	finally:
		bus.terminate()
		bus.wait()
sys.exit(result)
