"""Draws widgets with the GTK themes: check_gtk.py <source folder> <build folder> <installed themes> <draw-themes> <engine>..."""
import sys
import unittest
from pathlib import Path

from engine_test import EngineTest

SOURCE, BUILD = map(Path, sys.argv[1:3])
INSTALLED, EngineTest.draw_themes, *EngineTest.engines = sys.argv[3:]
del sys.argv[1:]


class GtkTest(EngineTest):
	def test_themes(self):
		"""Each theme finds its engine and images, also when a program changes from one to the other."""
		names = []
		for folder in SOURCE.glob("gtk-themes/*"):
			(self.themes / folder.name).mkdir()
			(self.themes / folder.name / "gtk-2.0").symlink_to(folder)
			names.append(folder.name)
		for folder in SOURCE.glob("*/gtk-2.0"):
			name = folder.parent.name
			(self.themes / name / "gtk-2.0").mkdir(parents=True)
			settings = (BUILD / name / "gtkrc").read_text()
			self.assertIn(INSTALLED, settings)
			(self.themes / name / "gtk-2.0/gtkrc").write_text(settings.replace(INSTALLED, str(self.themes)))
			if (folder.parent / "pixmaps").is_dir():
				(self.themes / name / "pixmaps").symlink_to(folder.parent / "pixmaps")
			names.append(name)

		styles, messages = self.draw(*names, *names)
		self.assertEqual(messages, "")
		plain = {name for name, style in zip(names, styles) if style == "GtkStyle"}
		# These use the drawing of GTK.
		self.assertEqual(plain, {"LargePrint", "LowContrast", "LowContrastLargePrint"})


unittest.main()
