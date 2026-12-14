"""Checks the index files: check_files.py <source folder> <build folder> [<folder of the gtk-engines themes>]"""
import configparser
import sys
import unittest
from pathlib import Path

SOURCE, BUILD = map(Path, sys.argv[1:3])
ENGINE_THEMES = sys.argv[3:]
del sys.argv[1:]

# Themes of the packages metacity, gnome-icon-theme and GTK
WINDOW_THEMES = {"Atlanta", "Crux", "Simple"}
ICON_THEMES = {"gnome"}
GTK_THEMES = {"Default"}


def read_index(path):
	index = configparser.RawConfigParser()
	index.optionxform = str
	index.read(path, encoding="utf-8")
	return index


ACCESSIBLE = sorted(folder.parent.name for folder in SOURCE.glob("*/gtk-2.0"))


class FileTest(unittest.TestCase):
	def test_icon_folders(self):
		"""The index of a theme names every folder that holds icons, as the icon theme specification asks."""
		themes = {folder: BUILD / folder.relative_to(SOURCE) / "index.theme" for folder in (SOURCE / "icon-themes").iterdir()}
		themes |= {SOURCE / name / "icons": SOURCE / name / "icons/index.theme" for name in ACCESSIBLE}
		for folder, path in themes.items():
			index = read_index(path)
			named = index["Icon Theme"]["Directories"].split(",")
			icons = (*folder.rglob("*.png"), *folder.rglob("*.svg"))
			for category in sorted({str(icon.parent.relative_to(folder)) for icon in icons}):
				with self.subTest(theme=str(folder), category=category):
					self.assertIn(category, named)
					self.assertIn(category, index)

	def test_parts(self):
		"""Every set names themes that exist, and has its name translated."""
		window_themes = WINDOW_THEMES | {folder.name for folder in (SOURCE / "metacity-themes").iterdir()}
		icon_themes = ICON_THEMES | {folder.name for folder in (SOURCE / "icon-themes").iterdir()} | set(ACCESSIBLE)
		gtk_themes = GTK_THEMES | {folder.name for folder in (SOURCE / "gtk-themes").iterdir()} | set(ACCESSIBLE)
		for folder in ENGINE_THEMES:
			gtk_themes |= {theme.name for theme in Path(folder).iterdir()}

		indexes = [*(BUILD / "desktop-themes").glob("*/index.theme"), *(BUILD / name / "index.theme" for name in ACCESSIBLE)]
		self.assertEqual(len(indexes), len(list((SOURCE / "desktop-themes").iterdir())) + len(ACCESSIBLE))
		for path in indexes:
			with self.subTest(theme=path.parent.name):
				index = read_index(path)
				parts = index["X-GNOME-Metatheme"]
				self.assertIn(parts["MetacityTheme"], window_themes)
				self.assertIn(parts["IconTheme"], icon_themes)
				if ENGINE_THEMES:
					self.assertIn(parts["GtkTheme"], gtk_themes)
				self.assertTrue(any(key.startswith("Name[") for key in index["Desktop Entry"]))
				self.assertNotIn("@", path.read_text(encoding="utf-8").replace("@Latn", ""))


unittest.main()
