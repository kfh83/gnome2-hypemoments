"""Runs a program with folders of its own, so it can't reach the keyrings, the bus or the display of the user."""

import os
import subprocess
import sys
import tempfile

USER_VARIABLES = (
	"DBUS_SESSION_BUS_ADDRESS",
	"DISPLAY",
	"GNOME_KEYRING_CONTROL",
	"WAYLAND_DISPLAY",
	"XDG_CACHE_HOME",
	"XDG_CONFIG_HOME",
)

with tempfile.TemporaryDirectory(prefix="keyring-test-") as home:
	env = {name: value for name, value in os.environ.items() if name not in USER_VARIABLES}
	for name in ("HOME", "XDG_DATA_HOME", "XDG_RUNTIME_DIR"):
		env[name] = os.path.join(home, name)
		os.mkdir(env[name], 0o700)
	status = subprocess.run(sys.argv[1:], env=env).returncode
sys.exit(status if status >= 0 else 128 - status)
