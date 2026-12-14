"""A modern icon theme in a home folder of its own, and the tool that makes it usable for GNOME 2."""
import os
import subprocess
import tempfile
import unittest
from pathlib import Path

# An image of one pixel
PNG = bytes.fromhex(
	"89504e470d0a1a0a0000000d49484452000000010000000108060000001f15c4890000000d49444154789c6360606060000000050001"
	"a5f645400000000049454e44ae426082")


class IconTest(unittest.TestCase):
	tool = ""

	def setUp(self):
		folder = tempfile.TemporaryDirectory(prefix="icon-test-")
		self.addCleanup(folder.cleanup)
		self.home = Path(folder.name)
		self.system = self.home / "system/icons"
		self.user = self.home / "user/icons"
		self.env = dict(os.environ, HOME=str(self.home), XDG_DATA_HOME=str(self.home / "user"),
			XDG_DATA_DIRS=str(self.home / "system"), LC_ALL="C.UTF-8")

	def add_theme(self, name, icons, inherits="hicolor", scale=()):
		"""Adds a theme from a mapping of its folders to the names of their icons."""
		lines = ["[Icon Theme]", f"Name={name}", "Comment=x", f"Inherits={inherits}", "Directories=" + ",".join(icons)]
		for folder, names in icons.items():
			context = "MimeTypes" if "mimetypes" in folder else "Actions"
			lines += [f"[{folder}]", "Size=16", f"Context={context}", "Type=Fixed"]
			if folder in scale:
				lines.append("Scale=2")
			(self.system / name / folder).mkdir(parents=True, exist_ok=True)
			for icon in names:
				(self.system / name / folder / f"{icon}.png").write_bytes(PNG)
		(self.system / name / "index.theme").write_text("\n".join(lines) + "\n")

	def run_tool(self, *arguments):
		return subprocess.run([self.tool, *arguments], env=self.env, capture_output=True, text=True)

	def bridge(self, theme):
		"""Makes the bridge and returns its links, from the path without the suffix to the path of the icon."""
		result = self.run_tool(theme)
		self.assertEqual((result.returncode, result.stderr), (0, ""))
		self.assertEqual(result.stdout, f"gnome-bridge-{theme}\n")
		folder = self.user / f"gnome-bridge-{theme}"
		return {str(link.relative_to(folder).with_suffix("")): str(link.readlink().relative_to(self.system))
			for link in folder.rglob("*") if link.is_symlink()}
