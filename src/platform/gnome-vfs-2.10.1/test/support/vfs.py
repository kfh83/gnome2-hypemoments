"""Runs the command-line programs of gnome-vfs on files in a private directory and on local servers."""
import os
import pathlib
import socketserver
import subprocess
import tempfile
import threading
import unittest


class VfsTest(unittest.TestCase):
	def setUp(self):
		directory = tempfile.TemporaryDirectory(prefix="vfs-")
		self.addCleanup(directory.cleanup)
		self.tmp = pathlib.Path(directory.name)
		self.env = dict(os.environ)

	def run_tool(self, name, *args):
		program = pathlib.Path(os.environ["VFS_PROGRAMS"], "gnomevfs-" + name)
		return subprocess.run([program, *map(str, args)], env=self.env, capture_output=True, timeout=20)

	def run_ok(self, name, *args):
		result = self.run_tool(name, *args)
		self.assertEqual(result.returncode, 0, result.stderr.decode(errors="replace"))
		return result.stdout

	def info(self, uri):
		"""The fields that gnomevfs-info prints, by name."""
		lines = self.run_ok("info", uri).decode().splitlines()
		return {name.strip(): value for name, value in (line.split(": ", 1) for line in lines)}

	def serve(self, handler):
		"""Start a server on a free local port and return the port."""
		server = socketserver.ThreadingTCPServer(("127.0.0.1", 0), handler)
		server.daemon_threads = True
		threading.Thread(target=server.serve_forever, kwargs={"poll_interval": 0.05}, daemon=True).start()
		self.addCleanup(server.server_close)
		self.addCleanup(server.shutdown)
		return server.server_address[1]
