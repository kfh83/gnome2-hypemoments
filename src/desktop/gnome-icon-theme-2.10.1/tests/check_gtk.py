"""Checks that GTK 2 finds old and modern names in a theme that gnome-icon-theme-bridge made."""
import subprocess
import sys
import unittest

from icon_fixture import IconTest


class GtkTest(IconTest):
	find_icons = ""

	def test_names(self):
		self.add_theme("new", {"16/places": ["user-home"]})
		self.add_theme("gnome", {"16/filesystems": ["gnome-fs-home", "gnome-fs-fifo"]})
		self.bridge("new")
		found = subprocess.run([self.find_icons, "gnome-bridge-new", "user-home", "gnome-fs-home", "gnome-fs-fifo", "nothing"],
			env=self.env, capture_output=True, text=True, check=True).stdout.splitlines()
		self.assertEqual(found, [
			str(self.system / "new/16/places/user-home.png"),
			str(self.user / "gnome-bridge-new/new/16/places/gnome-fs-home.png"),
			str(self.system / "gnome/16/filesystems/gnome-fs-fifo.png"),
			"none",
		])


IconTest.tool, GtkTest.find_icons = sys.argv.pop(1), sys.argv.pop(1)
unittest.main()
