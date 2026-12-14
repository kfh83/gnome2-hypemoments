"""Files read and written through an SFTP server on this machine."""
import os
import unittest

from support.vfs import VfsTest


class SftpTest(VfsTest):
	def uri(self, name=""):
		return f"sftp://localhost{self.tmp}/{name}"

	def test_copy_and_read(self):
		data = os.urandom(1_000_000)
		(self.tmp / "a").write_bytes(data)
		self.run_ok("copy", self.uri("a"), self.uri("b"))
		self.assertEqual((self.tmp / "b").read_bytes(), data)
		self.assertEqual(self.run_ok("cat", self.uri("b")), data)

	def test_list(self):
		names = {f"file{i}" for i in range(300)}
		for name in names:
			(self.tmp / name).touch()
		listing = self.run_ok("ls", self.uri()).decode()
		self.assertEqual({line.split("\t")[0].rstrip() for line in listing.splitlines()} - {".", ".."}, names)

	def test_rename_remove_and_missing_file(self):
		(self.tmp / "a").write_bytes(b"text\n")
		self.run_ok("mkdir", self.uri("dir"))
		self.run_ok("mv", self.uri("a"), self.uri("dir/b"))
		self.assertEqual(self.info(self.uri("dir/b"))["Size"], "5")
		self.run_ok("rm", self.uri("dir/b"))

		# Each tool asks for the file in another way.
		for tool in ("info", "cat", "ls", "rm"):
			with self.subTest(tool=tool):
				result = self.run_tool(tool, self.uri("dir/b"))
				self.assertIn(b"File not found", result.stdout + result.stderr)


if __name__ == "__main__":
	unittest.main()
