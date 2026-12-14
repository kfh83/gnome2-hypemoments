"""Draws widgets with the engines: check_themes.py <draw-themes> <folder of themes> <engine>..."""
import os
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

DRAW, THEMES, *ENGINES = sys.argv[1:]
del sys.argv[1:]

STYLES = {
	"clearlooks": "ClearlooksStyle",
	"crux-engine": "CruxStyle",
	"hcengine": "HcStyle",
	"industrial": "IndustrialStyle",
	"lighthouseblue": "LighthouseBlueStyle",
	"metal": "MetalStyle",
	"mist": "MistStyle",
	"redmond95": "RedmondStyle",
	"smooth": "SmoothStyle",
	"thinice": "ThiniceStyle",
}

# What every kind of value looks like in options of other versions
UNKNOWN_OPTIONS = """
	other_style = GUMMY
	other_number = 3.5
	other_negative = -1
	other_word = TRUE
	other_text = "text"
	other_color = @named
	other_shade = shade (1.2, shade (0.5, "#102030"))
	other_colors[NORMAL] = { 0.5, 0.5, 0.5 }
	other_group { inner = { 1, 2 } }
"""

# Parts of the smooth engine that no theme of this package sets
SMOOTH_OPTIONS = """
	fill { style = shade_gradient shade1 = 1.1 shade2 = 0.9 }
	real_sliders = TRUE
	resize_grip = TRUE
	line { style = smoothed thickness = 1 }
	trough { show_value = TRUE }
	focus { width[NORMAL] = 2 width[PRELIGHT] = -1 pattern[NORMAL] = "\\1\\2" }
	arrow { up { prelight { tail = 1 } } style = clean }
	check { style = cross }
	option { style = checkmark }
	tabs { style = triangle }
"""


class ThemeTest(unittest.TestCase):
	def setUp(self):
		folder = tempfile.TemporaryDirectory(prefix="engine-test-")
		self.addCleanup(folder.cleanup)
		self.home = Path(folder.name)
		self.themes = self.home / ".themes"
		self.themes.mkdir()
		engines = self.home / "gtk/2.10.0/engines"
		engines.mkdir(parents=True)
		for engine in ENGINES:
			(engines / Path(engine).name).symlink_to(Path(engine).resolve())

	def add_theme(self, name, engine, options):
		folder = self.themes / name / "gtk-2.0"
		folder.mkdir(parents=True)
		(folder / "gtkrc").write_text(f'style "all" {{\n\tengine "{engine}" {{\n{options}}}\n}}\nclass "GtkWidget" style "all"\n')

	def draw(self, *themes):
		"""Returns the type of the style in each theme, and the messages."""
		env = os.environ | {"HOME": str(self.home), "GTK_PATH": str(self.home / "gtk"), "LC_ALL": "C.UTF-8"}
		result = subprocess.run([DRAW, str(self.home), *themes], env=env, capture_output=True, text=True)
		self.assertEqual(result.returncode, 0, result.stderr)
		return [line.split()[1] for line in result.stdout.splitlines()], result.stderr

	def test_package_themes(self):
		"""Each theme is drawn by its engine, also when a program changes from one theme to the other and back."""
		names = []
		for theme in sorted(Path(THEMES).iterdir()):
			if theme.is_dir():
				(self.themes / theme.name).symlink_to(theme.resolve())
				names.append(theme.name)
		styles, messages = self.draw(*names, *names)
		self.assertEqual(styles, [STYLES["redmond95" if name == "Redmond" else "crux-engine" if name == "Crux" else name.lower()]
			for name in names] * 2)
		# The images of Crux are found once it is installed.
		self.assertEqual([line for line in messages.splitlines() if line and "Unable to locate image file" not in line], [])

	def test_unknown_options(self):
		"""A theme for another version of an engine is used without the options that this version lacks."""
		engines = [engine for engine in STYLES if engine != "crux-engine"]
		for engine in engines:
			self.add_theme(engine, engine, UNKNOWN_OPTIONS)
		self.assertEqual(self.draw(*engines), ([STYLES[engine] for engine in engines], ""))

	def test_crux_without_images(self):
		for name, options in (("empty", ""), ("unknown", UNKNOWN_OPTIONS)):
			self.add_theme(name, "crux-engine", options)
			self.assertEqual(self.draw(name), (["GtkStyle"], ""))

	def test_crux_missing_images(self):
		"""A part without its image isn't drawn."""
		(self.home / "broken.png").write_text("no picture")
		self.add_theme("none", "crux-engine", 'stock { "CHECK" { border = { 1, 1, 1, 1 } } }\n')
		self.add_theme("broken", "crux-engine", f'stock {{ "CHECK" {{ image = "{self.home}/broken.png" }} }}\n')
		self.assertEqual(self.draw("none"), (["CruxStyle"], ""))
		styles, messages = self.draw("broken")
		self.assertEqual(styles, ["CruxStyle"])
		self.assertEqual(messages.count("broken.png"), 1)

	def test_crux_palette(self):
		for name, color in (("hole", "<2>"), ("outside", "<9>")):
			self.add_theme(name, "crux-engine", f"gradient[NORMAL] = {color}\n")
			self.assertIn("[!]", self.draw(name)[1])

	def test_broken_options(self):
		"""A mistake in a theme leaves a message, and the program keeps running."""
		mistakes = {
			"clearlooks": "contrast = \n",
			"crux-engine": 'stock { "NO_SUCH_IMAGE" { } }\n',
			"industrial": "unknown\n",
			"lighthouseblue": "unknown = }\n",
			"mist": "1\n",
			"smooth": "unknown { {\n",
			"thinice": "rect_scrollbar = 5\n",
		}
		for engine, options in mistakes.items():
			with self.subTest(engine=engine):
				self.add_theme(engine, engine, options)
				self.assertIn("gtkrc:", self.draw(engine)[1])

	def test_smooth_options(self):
		self.add_theme("smooth", "smooth", SMOOTH_OPTIONS)
		self.assertEqual(self.draw("smooth"), (["SmoothStyle"], ""))


unittest.main()
