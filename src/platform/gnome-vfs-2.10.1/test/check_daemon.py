"""Local files that the daemon reads and writes for its clients."""
import os
import pathlib
import select
import signal
import subprocess
import unittest

from support.vfs import VfsTest


def daemons():
	"""Process ids of the daemons that use this test's home directory."""
	home = b"HOME=" + os.environ["HOME"].encode()
	found = []
	for process in pathlib.Path("/proc").glob("[0-9]*"):
		try:
			if b"gnome-vfs-daemon" in (process / "cmdline").read_bytes() and \
					home in (process / "environ").read_bytes().split(b"\0"):
				found.append(int(process.name))
		except OSError:
			pass
	return found


class DaemonTest(VfsTest):
	def test_copy_and_read(self):
		data = os.urandom(100_000)
		(self.tmp / "a").write_bytes(data)
		self.run_ok("copy", self.tmp / "a", self.tmp / "b")
		self.assertEqual((self.tmp / "b").read_bytes(), data)
		self.assertEqual(self.run_ok("cat", self.tmp / "b"), data)
		self.assertEqual(len(daemons()), 1)

	def test_list(self):
		names = {f"file {i}" for i in range(300)}
		for name in names:
			(self.tmp / name).touch()
		listing = self.run_ok("ls", self.tmp).decode()
		self.assertEqual({line.split("\t")[0].rstrip() for line in listing.splitlines()} - {".", ".."}, names)

	def test_info(self):
		(self.tmp / "a").write_bytes(b"text\n" * 20)
		info = self.info(self.tmp / "a")
		self.assertEqual((info["Size"], info["MIME type"]), ("100", "text/plain"))
		result = self.run_tool("info", self.tmp / "missing")
		self.assertIn(b"File not found", result.stderr)

	def test_lost_daemon_is_an_error(self):
		(self.tmp / "a").touch()
		shell = pathlib.Path(os.environ["VFS_PROGRAMS"], "../test/test-shell")
		# The shell writes each line at once only to a terminal.
		terminal, output_end = os.openpty()
		self.addCleanup(os.close, terminal)
		process = subprocess.Popen([shell], env=self.env, cwd=self.tmp, stdin=subprocess.PIPE,
		                           stdout=output_end, stderr=output_end)
		self.addCleanup(process.kill)
		os.close(output_end)

		def command(line, expected):
			process.stdin.write(line + b"\n")
			process.stdin.flush()
			output = b""
			while expected not in output:
				self.assertTrue(select.select([terminal], [], [], 20)[0], output)
				output += os.read(terminal, 4096)

		command(b"open 1 a", b"open")
		command(b"handleinfo 1", b"gid:")
		for pid in daemons():
			os.kill(pid, signal.SIGKILL)
		command(b"handleinfo 1", b"Internal error")
		process.communicate(b"quit\n", timeout=20)
		self.assertEqual(process.returncode, 0)


if __name__ == "__main__":
	unittest.main()
