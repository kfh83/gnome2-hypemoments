"""The gnome-vfs daemon that a test uses."""
import os
import pathlib


def daemons():
	"""Process ids of the daemons that use this test's home directory."""
	home = b"HOME=" + os.environ["HOME"].encode()
	found = []
	for process in pathlib.Path("/proc").glob("[0-9]*"):
		try:
			if b"gnome-vfs-daemon" in (process / "cmdline").read_bytes() and \
					home in (process / "environ").read_bytes().split(b"\0"):
				found.append(int(process.name))
		except OSError:
			pass
	return found
