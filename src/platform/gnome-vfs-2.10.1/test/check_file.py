"""Local files through the file module."""
import os
import unittest

from support.vfs import VfsTest


class FileTest(VfsTest):
	def test_copy_move_and_remove(self):
		data = os.urandom(100_000)
		(self.tmp / "a").write_bytes(data)
		self.run_ok("copy", self.tmp / "a", self.tmp / "b")
		self.run_ok("mv", self.tmp / "b", self.tmp / "c")
		self.assertEqual((self.tmp / "c").read_bytes(), data)
		self.assertFalse((self.tmp / "b").exists())
		self.run_ok("rm", self.tmp / "c")
		self.assertFalse((self.tmp / "c").exists())

	def test_list_shows_every_entry(self):
		names = {f"file {i}" for i in range(300)} | {"n" * 255}
		for name in names:
			(self.tmp / name).touch()
		listing = self.run_ok("ls", self.tmp).decode()
		self.assertEqual({line.split("\t")[0].rstrip() for line in listing.splitlines()} - {".", ".."}, names)

	def test_info_of_a_symbolic_link(self):
		(self.tmp / "link").symlink_to("x" * 200)
		self.assertEqual(self.info(self.tmp / "link")["Symlink to"], str(self.tmp / ("x" * 200)))

	def test_mkdir_with_parents(self):
		self.run_ok("mkdir", "-p", self.tmp / "a/b/c")
		self.assertTrue((self.tmp / "a/b/c").is_dir())


if __name__ == "__main__":
	unittest.main()
