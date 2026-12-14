"""MIME types found from the content of a file with a private shared MIME database."""
import struct
import unittest

from support.vfs import VfsTest


class MagicTest(VfsTest):
	def setUp(self):
		super().setUp()
		(self.tmp / "mime").mkdir()
		self.env.update(XDG_DATA_HOME=str(self.tmp), XDG_DATA_DIRS=str(self.tmp))

	def type_of(self, data, value, options=b""):
		"""The type of a file that holds data, with one rule that looks for value at its start."""
		rule = b">0=" + struct.pack(">H", len(value)) + value + options + b"\n"
		(self.tmp / "mime/magic").write_bytes(b"MIME-Magic\0\n[50:application/x-demo]\n" + rule)
		(self.tmp / "file").write_bytes(data + b"\0" * 64)
		return self.info(self.tmp / "file")["MIME type"]

	def test_bytes(self):
		self.assertEqual(self.type_of(b"\x01demo", b"\x01demo"), "application/x-demo")
		self.assertNotEqual(self.type_of(b"\x01other", b"\x01demo"), "application/x-demo")

	def test_range(self):
		"""The range is the number of places where the value may start, which is 1 when the rule has none."""
		for offset, options, found in ((1, b"", False), (2, b"+3", True), (3, b"+3", False)):
			with self.subTest(offset=offset, options=options):
				mime = self.type_of(b"\0" * offset + b"\x01demo", b"\x01demo", options)
				self.assertEqual(mime == "application/x-demo", found)

	def test_words_in_host_order(self):
		"""The database stores every word big-endian, and the file holds them in the order of this machine."""
		for code, size in (("H", 2), ("I", 4)):
			with self.subTest(size=size):
				numbers = range(1, 41)
				stored = struct.pack(f">40{code}", *numbers)
				data = struct.pack(f"=40{code}", *numbers)
				self.assertEqual(self.type_of(data, stored, b"~%d" % size), "application/x-demo")


class NameTest(VfsTest):
	def setUp(self):
		super().setUp()
		(self.tmp / "mime").mkdir()
		self.env.update(XDG_DATA_HOME=str(self.tmp), XDG_DATA_DIRS=str(self.tmp))
		(self.tmp / "file.demo").write_bytes(b"text")

	def type_of_file(self):
		return self.info(self.tmp / "file.demo")["MIME type"]

	def test_weight(self):
		"""A pattern belongs to the type that gives it the most weight, wherever the list names that type."""
		(self.tmp / "mime/globs").write_text("application/x-heavy:*.demo\napplication/x-light:*.demo\n")
		lines = ["60:application/x-heavy:*.demo:cs", "40:application/x-light:*.demo"]
		for order in (lines, lines[::-1]):
			with self.subTest(order=order):
				(self.tmp / "mime/globs2").write_text("# comment\n" + "\n".join(order) + "\n")
				self.assertEqual(self.type_of_file(), "application/x-heavy")

	def test_list_without_weights(self):
		(self.tmp / "mime/globs").write_text("application/x-demo:*.demo\n")
		self.assertEqual(self.type_of_file(), "application/x-demo")


if __name__ == "__main__":
	unittest.main()
