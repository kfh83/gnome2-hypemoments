#!/usr/bin/env python3
"""Download, verify and extract the sources listed in the manifests.

A manifest line holds a SHA-256, the folder the source belongs to and its URL, separated by spaces.
Tarballs go to tarballs/<folder>/ and their trees to src/<folder>/. An existing tree is never touched.
"""
import argparse
import concurrent.futures
import hashlib
import pathlib
import shutil
import sys
import tarfile
import tempfile
import urllib.parse
import urllib.request

ROOT = pathlib.Path(__file__).resolve().parent.parent


def read_manifest(path):
	for line in path.read_text().splitlines():
		if line and not line.startswith("#"):
			sha256, folder, url = line.split()
			yield sha256, folder, url


def digest(path):
	with path.open("rb") as file:
		return hashlib.file_digest(file, "sha256").hexdigest()


def download(sha256, folder, url):
	target = ROOT / "tarballs" / folder / urllib.parse.unquote(url.rsplit("/", 1)[1])
	if not target.exists():
		target.parent.mkdir(parents=True, exist_ok=True)
		partial = target.with_name(target.name + ".part")
		with urllib.request.urlopen(url, timeout=60) as response, partial.open("wb") as file:
			shutil.copyfileobj(response, file)
		partial.rename(target)

	actual = digest(target)
	if actual != sha256:
		raise ValueError(f"{target}: expected SHA-256 {sha256}, found {actual}")
	return target


def extract(tarball, folder):
	parent = ROOT / "src" / folder
	parent.mkdir(parents=True, exist_ok=True)
	stem = tarball.name.rsplit(".tar.", 1)[0]
	if (parent / stem).exists():
		return False

	# Extract beside the target so that an interrupted run leaves no half-filled tree under the final name.
	with tempfile.TemporaryDirectory(dir=parent, prefix=".extract-") as staging:
		with tarfile.open(tarball) as archive:
			archive.extractall(staging, filter="data")
		entries = list(pathlib.Path(staging).iterdir())
		if len(entries) != 1 or not entries[0].is_dir():
			raise ValueError(f"{tarball}: expected one top-level folder, found {[e.name for e in entries]}")
		entries[0].rename(parent / stem)
	return True


def main():
	parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
	parser.add_argument("manifests", nargs="*", type=pathlib.Path, help="default: every file in manifests/")
	parser.add_argument("--no-extract", action="store_true", help="only download and verify")
	args = parser.parse_args()

	manifests = args.manifests or sorted((ROOT / "manifests").glob("*.txt"))
	entries = [entry for manifest in manifests for entry in read_manifest(manifest)]
	failures = []

	def process(entry):
		tarball = download(*entry)
		return not args.no_extract and extract(tarball, entry[1])

	extracted = 0
	with concurrent.futures.ThreadPoolExecutor(4) as pool:
		jobs = {pool.submit(process, entry): entry for entry in entries}
		for job in concurrent.futures.as_completed(jobs):
			try:
				extracted += job.result()
			except (OSError, ValueError, tarfile.TarError) as error:
				failures.append(f"{jobs[job][2]}: {error}")

	for failure in sorted(failures):
		print(failure, file=sys.stderr)
	print(f"{len(entries) - len(failures)} of {len(entries)} sources verified, {extracted} newly extracted")
	return 1 if failures else 0


if __name__ == "__main__":
	sys.exit(main())
