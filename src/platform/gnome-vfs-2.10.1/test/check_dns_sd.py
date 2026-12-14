"""Services on the local network, from an Avahi daemon in a private network, and in DNS, from a small DNS server."""
import os
import pathlib
import select
import socket
import struct
import subprocess
import threading
import time
import unittest
from xml.sax.saxutils import escape

from support.vfs import VfsTest

RUN = pathlib.Path("/run")
SERVICES = pathlib.Path("/etc/avahi/services")
TYPE = "_ftp._tcp"


def command(*args):
	subprocess.run(list(map(str, args)), check=True)


def setUpModule():
	"""Two network interfaces, and a user for Avahi that exists in the private namespace."""
	command("ip", "link", "set", "lo", "up")
	for number, name in enumerate(("one", "two")):
		command("ip", "link", "add", name, "type", "dummy")
		command("ip", "address", "add", f"10.77.{number}.1/24", "dev", name)
		command("ip", "link", "set", name, "up", "multicast", "on")
	command("mount", "-t", "tmpfs", "none", RUN)
	(RUN / "services").mkdir()
	command("mount", "--bind", RUN / "services", SERVICES)
	for name, text in {
		"passwd": "root:x:0:0::/:/bin/sh\navahi:x:0:0::/:/bin/sh\n",
		"group": "root:x:0:\navahi:x:0:\n",
		"resolv.conf": "nameserver 127.0.0.1\noptions timeout:1 attempts:1\n",
	}.items():
		(RUN / name).write_text(text)
		command("mount", "--bind", RUN / name, pathlib.Path("/etc", name).resolve())
	(RUN / "avahi.conf").write_text("[server]\nhost-name=tester\nuse-ipv6=no\ndeny-interfaces=lo\n")


class DnsSdTest(VfsTest):
	def setUp(self):
		super().setUp()
		self.avahi = None
		self.addCleanup(self.stop_avahi)

	def start_avahi(self):
		self.avahi = subprocess.Popen(
			[os.environ["AVAHI_DAEMON"], "-f", RUN / "avahi.conf", "--no-drop-root", "--no-chroot", "--no-rlimits"],
			stderr=subprocess.PIPE, text=True)
		while "Server startup complete" not in (line := self.avahi.stderr.readline()):
			if not line:
				raise RuntimeError("avahi-daemon stopped")
		# Keep the pipe empty.
		threading.Thread(target=self.avahi.stderr.read, daemon=True).start()

	def stop_avahi(self):
		if self.avahi:
			self.avahi.terminate()
			self.avahi.wait()
			self.avahi = None
		for path in SERVICES.iterdir():
			path.unlink()

	def publish(self, name, service_type=TYPE, port=2121, text=()):
		records = "".join(f"<txt-record>{escape(record)}</txt-record>" for record in text)
		new = RUN / "new"
		new.write_text(f'<?xml version="1.0"?><service-group><name>{escape(name)}</name><service>'
		               f"<type>{service_type}</type><port>{port}</port>{records}</service></service-group>")
		new.rename(RUN / "new.service")
		(SERVICES / f"{len(list(SERVICES.iterdir()))}.service").write_bytes((RUN / "new.service").read_bytes())

	def tool(self, *args):
		result = subprocess.run([os.environ["TEST_DNS_SD"], *map(str, args)], env=self.env,
		                        capture_output=True, text=True, timeout=30)
		self.assertEqual(result.returncode, 0, result.stderr)
		return [line.split("\t") for line in result.stdout.splitlines()]

	def wait(self, get, expected):
		deadline = time.monotonic() + 10
		while (value := get()) != expected:
			self.assertLess(time.monotonic(), deadline, value)
			time.sleep(0.1)


class LocalTest(DnsSdTest):
	def test_no_avahi(self):
		self.assertEqual(self.tool("browse", "local", TYPE), [["Generic error"]])
		self.assertEqual(self.tool("resolve", "local", TYPE, "Files", 500), [["Generic error"]])
		self.assertEqual(self.tool("resolve-wait", "local", TYPE, "Files", 300), [["Host not found"]])
		self.assertEqual(self.run_ok("ls", "dns-sd://local/"), b"")

	def test_browse(self):
		self.publish("My. Files/1")
		self.start_avahi()
		# It is on two interfaces and counts once.
		self.wait(lambda: self.tool("browse", "local", TYPE), [["service", "My. Files/1", TYPE, "local"]])

	def test_resolve(self):
		self.publish("Files", port=2122, text=["path=/pub", "flag", "u=me"])
		self.start_avahi()
		self.wait(lambda: len(self.tool("browse", "local", TYPE)), 1)
		for action in ("resolve", "resolve-wait"):
			[[host, port, *text]] = self.tool(action, "local", TYPE, "Files", 5000)
			self.assertRegex(host, r"^10\.77\.[01]\.1$")
			self.assertEqual((port, sorted(text)), ("2122", ["flag=(none)", "path=/pub", "u=me"]))
			self.assertEqual(self.tool(action, "local", TYPE, "Nothing", 500), [["Host not found"]])
		self.assertEqual(self.tool("cancel", "local", TYPE, "Files", 5000), [])

	def test_events(self):
		self.publish("First")
		process = subprocess.Popen([os.environ["TEST_DNS_SD"], "browse-events", "local", TYPE], env=self.env,
		                           stdin=subprocess.PIPE, stdout=subprocess.PIPE)
		self.addCleanup(process.stdout.close)
		self.addCleanup(process.kill)

		def event():
			self.assertTrue(select.select([process.stdout], [], [], 10)[0], "no event")
			return os.read(process.stdout.fileno(), 4096).decode()

		# The service may start later, stop and come back.
		self.start_avahi()
		self.assertEqual(event(), f"added\tFirst\t{TYPE}\tlocal\n")
		self.publish("Second")
		self.assertEqual(event(), f"added\tSecond\t{TYPE}\tlocal\n")
		(SERVICES / "1.service").unlink()
		self.assertEqual(event(), f"removed\tSecond\t{TYPE}\tlocal\n")
		self.stop_avahi()
		self.assertEqual(event(), f"removed\tFirst\t{TYPE}\tlocal\n")
		self.publish("Third")
		self.start_avahi()
		self.assertEqual(event(), f"added\tThird\t{TYPE}\tlocal\n")

		process.stdin.close()
		self.assertEqual(process.wait(10), 0)

	def test_folder(self):
		self.publish("Files", text=["path=/pub"])
		self.publish("Shell", "_sftp-ssh._tcp", 22)
		self.publish("Printer", "_ipp._tcp")
		self.start_avahi()
		self.wait(lambda: sorted(line.split(b"\t")[0] for line in self.run_ok("ls", "dns-sd://local/").splitlines()),
		          [b"Files._ftp._tcp.local", b"Shell._sftp-ssh._tcp.local"])
		link = self.run_ok("cat", "dns-sd://local/Files._ftp._tcp.local").decode()
		self.assertRegex(link, r"(?m)^URL=ftp://10\.77\.[01]\.1:2121/pub$")
		self.assertIn("\nName=Files\n", link)

	def test_text_from_the_network_adds_no_keys(self):
		self.publish("Files", text=["path=/pub\nType=Application\nExec=reboot"])
		self.start_avahi()
		self.wait(lambda: len(self.tool("browse", "local", TYPE)), 1)
		lines = self.run_ok("cat", "dns-sd://local/Files._ftp._tcp.local").decode().splitlines()
		self.assertIn("Type=FSDevice", lines)
		self.assertEqual([line for line in lines if line.startswith(("Exec", "Type=App"))], [])


def dns_name(name):
	return b"".join(bytes([len(part)]) + part for part in name) + b"\0"


class DnsServer:
	"""Answers every question over TCP with the same records."""
	def __init__(self, *records, flags=0x8180):
		self.records = records
		self.flags = flags
		self.socket = socket.create_server(("127.0.0.1", 53))
		threading.Thread(target=self.run, daemon=True).start()

	def run(self):
		while True:
			try:
				connection, _ = self.socket.accept()
			except OSError:
				return
			with connection:
				while header := connection.recv(2):
					query = connection.recv(struct.unpack(">H", header)[0])
					end = query.index(b"\0", 12) + 5
					reply = query[:2] + struct.pack(">HHHHH", self.flags, 1, len(self.records), 0, 0) + query[12:end]
					for kind, data in self.records:
						reply += b"\xc0\x0c" + struct.pack(">HHIH", kind, 1, 60, len(data)) + data
					connection.sendall(struct.pack(">H", len(reply)) + reply)

	def close(self):
		# This also ends an accept that is waiting.
		self.socket.shutdown(socket.SHUT_RDWR)
		self.socket.close()


class UnicastTest(DnsSdTest):
	PTR, TXT, SRV = 12, 16, 33

	def serve(self, *records, **kwargs):
		server = DnsServer(*records, **kwargs)
		self.addCleanup(server.close)

	def test_browse(self):
		name = dns_name([b"My. Files", b"_ftp", b"_tcp", b"example", b"org"])
		self.serve((self.PTR, name))
		self.assertEqual(self.tool("browse", "example.org", TYPE), [["service", "My. Files", TYPE, "example.org"]])

	def test_resolve(self):
		self.serve((self.SRV, struct.pack(">HHH", 0, 0, 2121) + dns_name([b"ftp", b"example", b"org"])),
		           (self.TXT, b"\x09path=/pub"))
		for action in ("resolve", "resolve-wait"):
			self.assertEqual(self.tool(action, "example.org", TYPE, "Files", 2000),
			                 [["ftp.example.org", "2121", "path=/pub"]])

	def test_truncated_reply(self):
		name = dns_name([b"Files", b"_ftp", b"_tcp", b"example", b"org"])
		self.serve((self.PTR, name), flags=0x8380)
		self.assertEqual(self.tool("browse", "example.org", TYPE), [["Generic error"]])


if __name__ == "__main__":
	unittest.main()
