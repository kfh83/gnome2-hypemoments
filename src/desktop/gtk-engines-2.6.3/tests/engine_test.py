"""A test case that draws widgets with GTK themes, in a home folder of its own."""
import os
import subprocess
import tempfile
import unittest
from pathlib import Path


class EngineTest(unittest.TestCase):
	# Set these before the tests run.
	draw_themes = None
	engines = []

	def setUp(self):
		folder = tempfile.TemporaryDirectory(prefix="engine-test-")
		self.addCleanup(folder.cleanup)
		self.home = Path(folder.name)
		self.themes = self.home / ".themes"
		self.themes.mkdir()
		engines = self.home / "gtk/2.10.0/engines"
		engines.mkdir(parents=True)
		for engine in self.engines:
			(engines / Path(engine).name).symlink_to(Path(engine).resolve())

	def draw(self, *themes):
		"""Returns the type of the style in each theme, and the messages."""
		env = os.environ | {"HOME": str(self.home), "GTK_PATH": str(self.home / "gtk"), "LC_ALL": "C.UTF-8"}
		result = subprocess.run([self.draw_themes, str(self.home), *themes], env=env, capture_output=True, text=True)
		self.assertEqual(result.returncode, 0, result.stderr)
		return [line.split()[1] for line in result.stdout.splitlines()], result.stderr
