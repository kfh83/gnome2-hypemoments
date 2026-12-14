"""Checks the themes that gnome-icon-theme-bridge makes."""
import sys
import unittest

from icon_fixture import IconTest


class BridgeTest(IconTest):
	def test_old_names(self):
		self.add_theme("new", {"16/places": ["user-home"], "32/places": ["user-home", "other"]})
		links = self.bridge("new")
		self.assertEqual(links["new/16/places/gnome-fs-home"], "new/16/places/user-home.png")
		self.assertEqual(links["new/32/places/gnome-fs-home"], "new/32/places/user-home.png")
		self.assertFalse([name for name in links if name.endswith("other")])

		index = (self.user / "gnome-bridge-new/index.theme").read_text()
		self.assertIn("Inherits=new,gnome\n", index)
		self.assertIn("[new/32/places]\nSize=16\n", index)

	def test_types(self):
		"""The icon of the type itself goes before the one that the table has for it."""
		self.add_theme("new", {"mimetypes": ["application-x-php", "text-html"], "apps": ["application-x-tool"]})
		links = self.bridge("new")
		self.assertEqual(links["new/mimetypes/gnome-mime-application-x-php"], "new/mimetypes/application-x-php.png")
		self.assertEqual(links["new/mimetypes/gnome-mime-text-html"], "new/mimetypes/text-html.png")
		self.assertNotIn("new/apps/gnome-mime-application-x-tool", links)

	def test_inherited(self):
		"""Icons of the themes that a theme inherits from count, after its own."""
		self.add_theme("new", {"a": ["folder"]}, inherits="base,missing,hicolor")
		self.add_theme("base", {"b": ["folder", "user-home"]}, inherits="new")
		links = self.bridge("new")
		self.assertEqual(links["new/a/gnome-fs-directory"], "new/a/folder.png")
		self.assertNotIn("base/b/gnome-fs-directory", links)
		self.assertEqual(links["base/b/gnome-fs-home"], "base/b/user-home.png")

	def test_own_old_names(self):
		self.add_theme("new", {"a": ["user-home", "gnome-fs-home", "folder"]})
		self.assertNotIn("new/a/gnome-fs-home", self.bridge("new"))

	def test_scaled_folders(self):
		self.add_theme("new", {"16": ["folder"], "16@2": ["folder", "user-home"]}, scale=["16@2"])
		links = self.bridge("new")
		self.assertIn("new/16/gnome-fs-directory", links)
		self.assertFalse([name for name in links if "@2" in name or "home" in name])

	def test_again(self):
		"""A second run follows the changes of the theme and leaves nothing else behind."""
		self.add_theme("new", {"a": ["folder", "user-home"]})
		self.bridge("new")
		(self.system / "new/a/user-home.png").unlink()
		links = self.bridge("new")
		self.assertIn("new/a/gnome-fs-directory", links)
		self.assertNotIn("new/a/gnome-fs-home", links)
		self.assertEqual([path.name for path in self.user.iterdir()], ["gnome-bridge-new"])
		self.assertTrue((self.system / "new/a/folder.png").exists())

	def test_theme_without_modern_names(self):
		self.add_theme("old", {"a": ["gnome-fs-home"]})
		self.assertEqual(self.run_tool("old").stdout, "old\n")
		self.assertEqual(self.run_tool("gnome").stdout, "gnome\n")
		self.assertEqual(list(self.user.iterdir()), [])

	def test_errors(self):
		for arguments, status in ((["missing"], 1), ([], 2), (["a", "b"], 2), (["../new"], 2), ([""], 2)):
			with self.subTest(arguments=arguments):
				result = self.run_tool(*arguments)
				self.assertEqual((result.returncode, result.stdout), (status, ""))
				self.assertTrue(result.stderr.startswith("[!] "), result.stderr)
		self.assertFalse(self.user.exists())


IconTest.tool = sys.argv.pop(1)
unittest.main()
