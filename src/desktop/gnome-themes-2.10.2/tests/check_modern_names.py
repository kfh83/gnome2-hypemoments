"""Looks icons up in GTK by their modern names: check_modern_names.py <source folder> <modern_links.py> <icon-names.txt> <find-icons>"""
import os
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

SOURCE = Path(sys.argv[1])
MODERN_LINKS, ICON_NAMES, FIND_ICONS = sys.argv[2:]
del sys.argv[1:]


class ModernNameTest(unittest.TestCase):
	def test_accessible_themes(self):
		names = {"folder": "gnome-fs-directory", "user-home": "gnome-fs-home", "user-trash": "gnome-fs-trash-empty",
			"audio-x-generic": "gnome-mime-audio", "folder-remote": "gnome-fs-share"}
		for theme in ("HighContrastLargePrint", "HighContrastLargePrintInverse", "LowContrastLargePrint"):
			with self.subTest(theme=theme), tempfile.TemporaryDirectory() as home:
				icons = Path(home, "icons")
				shutil.copytree(SOURCE / theme / "icons", icons / theme)
				for line in subprocess.run([sys.executable, MODERN_LINKS, ICON_NAMES, theme, SOURCE / theme / "icons"], check=True,
					capture_output=True, text=True).stdout.splitlines():
					folder, name, target = line.split()
					(icons / folder / name).symlink_to(target)

				environment = dict(os.environ, HOME=home, XDG_DATA_HOME=home, XDG_DATA_DIRS=home)
				found = subprocess.run([FIND_ICONS, theme, *names], env=environment, check=True, capture_output=True, text=True).stdout
				for (modern, old), path in zip(names.items(), found.splitlines(), strict=True):
					self.assertEqual(Path(path).parent.parent, icons / theme / "48x48", modern)
					self.assertEqual(Path(path).resolve().stem, old)


unittest.main()
