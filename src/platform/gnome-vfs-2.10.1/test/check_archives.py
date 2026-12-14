"""Compressed files and archives, which are read through a URI chained to the file's own."""
import bz2
import gzip
import io
import random
import tarfile
import unittest

from support.vfs import VfsTest

DATA = random.Random(1).randbytes(50_000) + b"end\n" * 20_000


class ArchiveTest(VfsTest):
	def test_gzip(self):
		(self.tmp / "f.gz").write_bytes(gzip.compress(DATA))
		self.assertEqual(self.run_ok("cat", f"file://{self.tmp}/f.gz#gzip:"), DATA)

	def test_bzip2(self):
		(self.tmp / "f.bz2").write_bytes(bz2.compress(DATA))
		self.assertEqual(self.run_ok("cat", f"file://{self.tmp}/f.bz2#bzip2:"), DATA)

	def test_tar(self):
		with tarfile.open(self.tmp / "f.tar", "w", format=tarfile.USTAR_FORMAT) as archive:
			for name in ("dir", "dir/one", "dir/two"):
				entry = tarfile.TarInfo(name)
				entry.size = 0 if name == "dir" else len(DATA)
				entry.type = tarfile.DIRTYPE if name == "dir" else tarfile.REGTYPE
				archive.addfile(entry, io.BytesIO(DATA))
		uri = f"file://{self.tmp}/f.tar#tar:/dir"
		self.assertEqual(self.run_ok("cat", uri + "/two"), DATA)
		listing = self.run_ok("ls", uri).decode()
		self.assertEqual({line.split("\t")[0].rstrip() for line in listing.splitlines()}, {"one", "two"})


if __name__ == "__main__":
	unittest.main()
