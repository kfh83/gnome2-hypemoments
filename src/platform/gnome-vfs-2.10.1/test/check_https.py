"""Which HTTPS servers are trusted."""
import http.server
import ssl
import subprocess
import unittest

from support.vfs import VfsTest


class Handler(http.server.BaseHTTPRequestHandler):
	requests = []

	def do_GET(self):
		self.requests.append(self.path)
		self.send_response(200)
		self.send_header("Content-Length", "6")
		self.end_headers()
		self.wfile.write(b"secret")

	def log_message(self, *args):
		pass


class HttpsTest(VfsTest):
	def setUp(self):
		super().setUp()
		Handler.requests = []

	def serve_https(self, names):
		"""Start a server with its own certificate for names. Returns the port and the certificate file."""
		certificate = self.tmp / "certificate.pem"
		key = self.tmp / "key.pem"
		subprocess.run(
			["openssl", "req", "-x509", "-newkey", "rsa:2048", "-nodes", "-days", "2", "-subj", "/CN=gnome-vfs test",
			"-addext", f"subjectAltName={names}", "-keyout", key, "-out", certificate],
			check=True, capture_output=True)
		context = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
		context.load_cert_chain(certificate, key)

		class TlsHandler(Handler):
			def setup(self):
				self.request = context.wrap_socket(self.request, server_side=True)
				super().setup()

		return self.serve(quiet(TlsHandler)), certificate

	def check_refused(self, uri):
		result = self.run_tool("cat", uri)
		self.assertEqual(result.returncode, 1)
		self.assertNotIn(b"secret", result.stdout)
		self.assertIn(b"certificate", result.stderr)
		self.assertEqual(Handler.requests, [])

	def test_trusted_address(self):
		port, certificate = self.serve_https("IP:127.0.0.1")
		self.env["SSL_CERT_FILE"] = str(certificate)
		self.assertEqual(self.run_ok("cat", f"https://127.0.0.1:{port}/a"), b"secret")

	def test_trusted_name(self):
		port, certificate = self.serve_https("DNS:localhost")
		self.env["SSL_CERT_FILE"] = str(certificate)
		self.assertEqual(self.run_ok("cat", f"https://localhost:{port}/a"), b"secret")

	def test_unknown_issuer(self):
		port, _ = self.serve_https("DNS:localhost,IP:127.0.0.1")
		self.check_refused(f"https://localhost:{port}/a")

	def test_other_name(self):
		port, certificate = self.serve_https("DNS:other.example")
		self.env["SSL_CERT_FILE"] = str(certificate)
		self.check_refused(f"https://localhost:{port}/a")

	def test_other_address(self):
		port, certificate = self.serve_https("IP:127.0.0.2")
		self.env["SSL_CERT_FILE"] = str(certificate)
		self.check_refused(f"https://127.0.0.1:{port}/a")


def quiet(handler):
	"""A refused certificate ends the handshake with an error that the test expects."""
	def run(*args):
		try:
			handler(*args)
		except (ssl.SSLError, ConnectionError):
			pass
	return run


if __name__ == "__main__":
	unittest.main()
