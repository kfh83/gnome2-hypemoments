"""Files and WebDAV collections on a local HTTP server."""
import http.server
import unittest

from support.vfs import VfsTest

DATA = b"0123456789abcdef" * 5000

COLLECTION = "<D:resourcetype><D:collection/></D:resourcetype>"
FILE = """<D:creationdate>Tue, 02 Jan 2001 03:04:05 GMT</D:creationdate>
<D:getlastmodified>Wed, 03 Jan 2001 03:04:05 GMT</D:getlastmodified>
<D:getcontentlength>1234</D:getcontentlength><D:getcontenttype>text/x-demo</D:getcontenttype><D:resourcetype/>"""


def multistatus(entries):
	responses = "".join(
		f"<D:response><D:href>{path}</D:href><D:propstat><D:prop>{properties}</D:prop>"
		"<D:status>HTTP/1.1 200 OK</D:status></D:propstat></D:response>"
		for path, properties in entries.items())
	return f'<?xml version="1.0"?><D:multistatus xmlns:D="DAV:">{responses}</D:multistatus>'.encode()


class Handler(http.server.BaseHTTPRequestHandler):
	protocol_version = "HTTP/1.1"
	requests = []

	def answer(self, code, body=b"", **headers):
		self.requests.append((self.command, self.path))
		self.rfile.read(int(self.headers.get("Content-Length", 0)))
		self.send_response(code)
		for name, value in headers.items():
			self.send_header(name.replace("_", "-"), value)
		self.send_header("Content-Length", str(len(body)))
		self.end_headers()
		if self.command != "HEAD":
			self.wfile.write(body)

	def redirect(self, path):
		self.answer(302, Location=f"http://{self.headers['Host']}{path}")

	def do_GET(self):
		if self.path.startswith("/old"):
			self.redirect("/new")
		elif self.path == "/new":
			self.answer(200, DATA, Content_Type="text/plain")
		else:
			self.answer(404)

	do_HEAD = do_GET

	def do_OPTIONS(self):
		if self.path.startswith("/loop"):
			self.redirect(self.path + "x")
		else:
			self.answer(200, DAV="1", Allow="OPTIONS, GET, HEAD, PROPFIND, MKCOL")

	def do_PROPFIND(self):
		if self.path == "/dav/file":
			entries = {"/dav/file": FILE}
		elif self.path == "/dav/moved/":
			return self.redirect("/dav/collection")
		else:
			entries = {"/dav/collection/": COLLECTION, "/dav/collection/one": FILE, "/dav/collection/sub/": COLLECTION}
		self.answer(207, multistatus(entries), Content_Type="text/xml")

	def do_MKCOL(self):
		if self.path == "/dav/new":
			self.answer(201)
		else:
			self.redirect(self.path + "x")

	def log_message(self, *args):
		pass


class HttpTest(VfsTest):
	def setUp(self):
		super().setUp()
		Handler.requests = []
		self.server = f"127.0.0.1:{self.serve(Handler)}"

	def test_get(self):
		self.assertEqual(self.run_ok("cat", f"http://{self.server}/new"), DATA)

	def test_get_follows_a_redirect(self):
		self.assertEqual(self.run_ok("cat", f"http://{self.server}/old"), DATA)

	def test_missing_file(self):
		self.assertNotEqual(self.run_tool("info", f"http://{self.server}/missing").returncode, 0)

	def test_properties(self):
		self.env["TZ"] = "UTC"
		info = self.info(f"dav://{self.server}/dav/file")
		self.assertEqual(info["Size"], "1234")
		self.assertEqual(info["MIME type"], "text/x-demo")
		self.assertEqual(info["Modification time"], "Wed Jan  3 03:04:05 2001")
		self.assertEqual(info["Change time"], "Tue Jan  2 03:04:05 2001")

	def test_make_collection(self):
		self.run_ok("mkdir", f"dav://{self.server}/dav/new")
		self.assertIn(("MKCOL", "/dav/new"), Handler.requests)

	def test_list_collection(self):
		for path in ("collection", "moved"):
			with self.subTest(path=path):
				listing = self.run_ok("ls", f"dav://{self.server}/dav/{path}").decode()
				self.assertEqual({line.split("\t")[0].rstrip() for line in listing.splitlines()}, {"one", "sub"})

	def test_endless_redirects_end_with_an_error(self):
		# The first one redirects MKCOL, and the second one redirects the OPTIONS request before it.
		for path in ("/dav/loop", "/loop/new"):
			with self.subTest(path=path):
				Handler.requests = []
				result = self.run_tool("mkdir", f"dav://{self.server}{path}")
				self.assertNotEqual(result.returncode, 0)
				self.assertLess(len(Handler.requests), 12)


if __name__ == "__main__":
	unittest.main()
