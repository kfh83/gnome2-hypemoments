"""Drives and volumes that the daemon finds through a UDisks2 service with made-up disks."""
import collections
import os
import pathlib
import select
import signal
import subprocess
import time
import unittest

from support.daemon import daemons
from support.vfs import VfsTest

# GLib puts a no-break space in a size.
UNNAMED = "[!] 4.0\u00a0GB Volume"
CDROM, HARDDRIVE, AUDIO_CD = 4, 3, 1

Drive = collections.namedtuple("Drive", "name device icon uri type visible")
Volume = collections.namedtuple("Volume", "name device icon uri type visible has_drive")


class Service:
	"""The running fake service."""
	def __init__(self, folder):
		self.process = subprocess.Popen([os.environ["FAKE_UDISKS2"], folder], text=True,
		                                stdin=subprocess.PIPE, stdout=subprocess.PIPE)
		self.ejected = []
		self.wait_for("ready")

	def wait_for(self, expected):
		while (line := self.process.stdout.readline().strip()) != expected:
			if not line:
				raise RuntimeError("The service stopped")
			self.ejected.append(line.removeprefix("ejected "))

	def send(self, command):
		self.process.stdin.write(command + "\n")
		self.process.stdin.flush()
		self.wait_for("ok")

	def stop(self):
		self.process.stdin.close()
		self.process.wait(10)
		self.process.stdout.close()


class DrivesTest(VfsTest):
	def setUp(self):
		super().setUp()
		self.mounts = self.tmp / "mounts"
		self.mounts.mkdir()
		self.addCleanup(self.unmount_all)
		self.fstab = self.tmp / "fstab"
		self.fstab.touch()
		subprocess.run(["mount", "--bind", self.fstab, "/etc/fstab"], check=True)
		self.addCleanup(subprocess.run, ["umount", "/etc/fstab"], check=True)
		self.service = None
		self.addCleanup(lambda: self.service and self.service.stop())
		# The daemon may still be dropping the drives of the test before.
		self.wait(lambda drives, volumes: not drives and not volumes)

	def unmount_all(self):
		for line in pathlib.Path("/proc/mounts").read_text().splitlines():
			if line.split()[1].startswith(str(self.tmp)):
				subprocess.run(["umount", "-l", line.split()[1]], check=True)

	def start(self, *commands):
		self.service = Service(self.mounts)
		for command in commands:
			self.service.send(command)

	def tool(self, *args):
		return subprocess.run([os.environ["TEST_DRIVES"], *args], env=self.env, capture_output=True, text=True, timeout=30)

	def list(self):
		"""Drives by name and volumes by device. Volumes of the real machine are left out."""
		drives, volumes = {}, {}
		for line in self.tool("list").stdout.splitlines():
			kind, *values = line.split("\t")
			values[4:] = map(int, values[4:])
			if kind == "drive":
				self.assertNotIn(values[0], drives)
				drives[values[0]] = Drive(*values)
			elif values[1].startswith("/dev/f"):
				volumes[values[1]] = Volume(*values)
		return drives, volumes

	def wait(self, condition):
		deadline = time.monotonic() + 8
		while not condition(*(state := self.list())):
			self.assertLess(time.monotonic(), deadline, state)
			time.sleep(0.1)
		return state

	def wait_for_drives(self, *names):
		return self.wait(lambda drives, volumes: set(drives) == set(names))

	def run_drive(self, action, name):
		result = self.tool(action, name)
		self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
		return Drive(*result.stdout.splitlines()[-1].split("\t")[1:])

	def test_service_starts_and_stops(self):
		self.assertEqual(self.list()[0], {})
		self.start("add-stick")
		drives, _ = self.wait_for_drives("Backup", "Photos-2005", UNNAMED)
		self.assertEqual(drives["Backup"], Drive("Backup", "/dev/fda1", "gnome-dev-removable", "", HARDDRIVE, 1))
		self.assertEqual(drives["Photos-2005"].icon, "gnome-dev-removable-usb")
		self.service.stop()
		self.service = None
		self.wait_for_drives()

	def test_daemon_starts_later(self):
		self.start()
		for pid in daemons():
			os.kill(pid, signal.SIGTERM)
		while daemons():
			time.sleep(0.02)
		self.assertEqual(set(self.list()[0]), {"Backup"})

	def test_stick(self):
		self.start()
		self.wait_for_drives("Backup")
		self.service.send("add-stick")
		self.wait_for_drives("Backup", "Photos-2005", UNNAMED)
		self.service.send("remove-stick")
		self.wait_for_drives("Backup")

	def test_new_label(self):
		self.start("label fda1 Archive")
		self.wait_for_drives("Archive")
		self.service.send("label fda1 Music")
		self.wait_for_drives("Music")

	def test_mount(self):
		self.start("add-stick")
		self.wait_for_drives("Backup", "Photos-2005", UNNAMED)
		uri = f"file://{self.mounts}/fdb1"
		# The mounted volume is there as soon as the operation is done.
		self.assertEqual(self.run_drive("mount", "Photos-2005").uri, uri)
		drives, volumes = self.list()
		self.assertEqual(volumes["/dev/fdb1"],
		                 Volume("Photos-2005", "/dev/fdb1", "gnome-dev-harddisk-usb", uri, HARDDRIVE, 1, 1))
		self.assertEqual(drives["Photos-2005"].uri, uri)

		# The desktop shows only what was plugged in.
		self.run_drive("mount", "Backup")
		self.assertEqual(self.list()[1]["/dev/fda1"].visible, 0)

		self.assertEqual(self.run_drive("unmount", "Photos-2005").uri, "")
		drives, volumes = self.list()
		self.assertEqual(set(volumes), {"/dev/fda1"})
		self.assertIn("Photos-2005", drives)

	def test_mount_by_another_program(self):
		self.start()
		self.wait_for_drives("Backup")
		(self.mounts / "x").mkdir()
		subprocess.run(["mount", "-t", "tmpfs", "/dev/fda1", self.mounts / "x"], check=True)
		_, volumes = self.wait(lambda drives, volumes: volumes)
		self.assertEqual((volumes["/dev/fda1"].name, volumes["/dev/fda1"].has_drive), ("Backup", 1))

	def test_mounted_before_the_service_starts(self):
		(self.mounts / "x").mkdir()
		subprocess.run(["mount", "-t", "tmpfs", "/dev/fda1", self.mounts / "x"], check=True)
		_, volumes = self.wait(lambda drives, volumes: volumes)
		self.assertEqual((volumes["/dev/fda1"].name, volumes["/dev/fda1"].has_drive), ("x", 0))
		self.start()
		self.wait(lambda drives, volumes: volumes["/dev/fda1"].name == "Backup" and volumes["/dev/fda1"].has_drive)

	def test_errors(self):
		self.start("refuse", "add-burner")
		self.wait_for_drives("Backup", "CD-RW/DVD-R")
		result = self.tool("mount", "Backup")
		self.assertEqual(result.returncode, 1)
		self.assertIn("Unable to mount the selected volume.\tNot allowed here", result.stdout)
		result = self.tool("mount", "CD-RW/DVD-R")
		self.assertEqual(result.returncode, 1)
		self.assertIn("There is probably no media in the device.", result.stdout)

	def test_eject_unmounts_the_whole_stick(self):
		self.start("add-stick")
		self.wait_for_drives("Backup", "Photos-2005", UNNAMED)
		self.run_drive("mount", "Photos-2005")
		self.run_drive("mount", UNNAMED)
		self.run_drive("eject", "Photos-2005")
		self.assertEqual(self.list()[1], {})
		self.service.send("remove-stick")
		self.assertEqual(self.service.ejected, ["stick"])

	def test_busy_stick_is_not_ejected(self):
		self.start("add-stick")
		self.wait_for_drives("Backup", "Photos-2005", UNNAMED)
		self.run_drive("mount", "Photos-2005")
		with open(self.mounts / "fdb1/open", "w"):
			result = self.tool("eject", "Photos-2005")
		self.assertIn("Unable to eject media\tThe target is busy", result.stdout)
		self.service.send("label fda1 Backup")
		self.assertEqual(self.service.ejected, [])

	def test_discs(self):
		self.start("add-burner")
		drives, volumes = self.wait_for_drives("Backup", "CD-RW/DVD-R")
		self.assertEqual(drives["CD-RW/DVD-R"], Drive("CD-RW/DVD-R", "/dev/fr0", "gnome-dev-removable", "", CDROM, 1))
		self.assertEqual(volumes, {})

		self.service.send("disc audio")
		_, volumes = self.wait(lambda drives, volumes: volumes)
		self.assertEqual(volumes["/dev/fr0"],
		                 Volume("Audio CD", "/dev/fr0", "gnome-dev-cdrom-audio", "cdda:///dev/fr0", AUDIO_CD, 1, 1))
		self.service.send("disc blank")
		_, volumes = self.wait(lambda drives, volumes: volumes and volumes["/dev/fr0"].type == CDROM)
		self.assertEqual(volumes["/dev/fr0"].uri, "burn:///")

		self.service.send("disc data")
		self.wait(lambda drives, volumes: not volumes)
		self.run_drive("mount", "CD-RW/DVD-R")
		self.assertEqual(self.list()[1]["/dev/fr0"].name, "Encyclopedia")

		# Unmounting a disc also ejects it.
		self.run_drive("unmount", "CD-RW/DVD-R")
		self.service.send("label fda1 Backup")
		self.assertEqual(self.service.ejected, ["burner"])
		self.assertEqual(self.list()[1], {})

	def test_fstab(self):
		self.fstab.write_text("/dev/fdb1 /mnt/photos vfat user,noauto 0 0\nserver:/files /mnt/files nfs user,noauto 0 0\n")
		self.wait_for_drives("photos", "files")

		# UDisks2 takes over the line of its device, and the share stays.
		self.start("add-stick", "fstab fdb1 /mnt/photos")
		drives, _ = self.wait_for_drives("files", "Backup", "Photos-2005", UNNAMED)
		self.assertEqual(drives["Photos-2005"].uri, "file:///mnt/photos")
		self.service.stop()
		self.service = None
		self.wait_for_drives("photos", "files")

	def test_events(self):
		self.start()
		self.wait_for_drives("Backup")
		process = subprocess.Popen([os.environ["TEST_DRIVES"], "events"], env=self.env, stdout=subprocess.PIPE)
		self.addCleanup(process.stdout.close)
		self.addCleanup(process.wait)
		self.addCleanup(process.kill)

		def events(count):
			output = b""
			while output.count(b"\n") < count:
				self.assertTrue(select.select([process.stdout], [], [], 8)[0], output)
				output += os.read(process.stdout.fileno(), 4096)
			return [tuple(line.split("\t")[:2]) for line in output.decode().splitlines()]

		self.assertEqual(events(1), [("ready",)])
		self.service.send("add-stick")
		self.assertEqual(sorted(events(2)), [("connected", "Photos-2005"), ("connected", UNNAMED)])
		self.run_drive("mount", "Photos-2005")
		self.assertEqual(events(1), [("mounted", "Photos-2005")])
		self.run_drive("unmount", "Photos-2005")
		self.assertEqual(events(1), [("unmounted", "Photos-2005")])
		self.service.send("remove-stick")
		self.assertEqual(sorted(events(2)), [("disconnected", "Photos-2005"), ("disconnected", UNNAMED)])


if __name__ == "__main__":
	unittest.main()
