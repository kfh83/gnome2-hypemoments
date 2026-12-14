"""Newsgroups on a local news server that can drop the connection."""
import socketserver
import unittest

from support.vfs import VfsTest

ARTICLES = {
	"<1@test>": ["first line", "second line"],
	"<2@test>": ["third line"],
}
OVERVIEW = [
	"1\tset - file.txt (1/2)\tme\tMon, 01 Jan 2001 00:00:00 GMT\t<1@test>\t\t2000\t2",
	"2\tset - file.txt (2/2)\tme\tMon, 01 Jan 2001 00:00:00 GMT\t<2@test>\t\t2000\t1",
]


class NewsHandler(socketserver.StreamRequestHandler):
	# The command that ends the connection, and the number of lines sent before that
	drop_at = None
	drop_after = 0
	extra_overview = []

	def send(self, *lines):
		self.wfile.write("".join(line + "\r\n" for line in lines).encode())

	def handle(self):
		self.send("200 ready")
		while line := self.rfile.readline().decode().strip():
			command, _, argument = line.partition(" ")
			if command == "GROUP":
				answer = ["211 2 1 2 " + argument]
			elif command == "XOVER":
				answer = ["224 overview", *self.extra_overview, *OVERVIEW, "."]
			elif command == "BODY":
				answer = ["222 body", *ARTICLES[argument], "."]
			elif command == "QUIT":
				self.send("205 bye")
				return
			else:
				answer = ["200 ok"]
			if line == self.drop_at:
				self.send(*answer[:self.drop_after])
				return
			self.send(*answer)


class NewsTest(VfsTest):
	def cat(self, **attributes):
		port = self.serve(type("Handler", (NewsHandler,), attributes))
		return self.run_tool("cat", f"nntp://127.0.0.1:{port}/test.group/file.txt")

	def test_parts_are_joined(self):
		result = self.cat()
		self.assertEqual(result.returncode, 0)
		self.assertEqual(result.stdout, b"first line\nsecond line\nthird line\n")

	def test_connection_lost_in_an_article(self):
		for count in (0, 1, 2):
			with self.subTest(lines=count):
				result = self.cat(drop_at="BODY <1@test>", drop_after=count)
				self.assertGreaterEqual(result.returncode, 0)
				self.assertNotIn(b"third line", result.stdout)

	def test_connection_lost_in_the_overview(self):
		result = self.cat(drop_at="XOVER 1-2", drop_after=2)
		self.assertGreaterEqual(result.returncode, 0)
		self.assertEqual(result.stdout, b"")

	def test_short_overview_line_is_skipped(self):
		self.assertEqual(self.cat(extra_overview=["1\tsubject"]).stdout, b"first line\nsecond line\nthird line\n")


if __name__ == "__main__":
	unittest.main()
