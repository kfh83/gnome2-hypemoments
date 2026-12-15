"""Check that xml2po extracts and merges the messages of the example documents.

Usage: check_xml2po.py <xml2po> <examples folder> <case>
"""
import pathlib
import re
import shutil
import subprocess
import sys
import tempfile


def xml2po(program, *arguments, folder):
	result = subprocess.run([sys.executable, program, *map(str, arguments)], cwd=folder, capture_output=True)
	assert result.returncode == 0, f"[!] xml2po failed: {result.stderr.decode()}"
	return result.stdout


def missing_messages(catalog, template):
	"""Whether the template lacks a message of the catalog"""
	return subprocess.run(["msgcmp", "--use-untranslated", template, catalog], capture_output=True).returncode != 0


def extract_matches_catalog(program, examples, folder):
	(folder / "two.pot").write_bytes(xml2po(program, examples / "two.xml", folder=folder))
	assert not missing_messages(examples / "two.po", folder / "two.pot"), "[!] A message of two.po was not extracted."
	assert not missing_messages(folder / "two.pot", examples / "two.po"), "[!] A message missing from two.po was extracted."


def gs_mode_covers_catalog(program, examples, folder):
	(folder / "one.pot").write_bytes(xml2po(program, "-m", "gs", examples / "one.xml", folder=folder))
	assert not missing_messages(examples / "one.po", folder / "one.pot"), "[!] A message of one.po was not extracted."


def merge_translates(program, examples, folder):
	shutil.copyfile(examples / "two.po", folder / "sr.po")
	merged = xml2po(program, "-p", "sr.po", examples / "two.xml", folder=folder).decode()
	assert re.search(r'<article[^>]* lang="sr"', merged), "[!] The merged document doesn't name its language."
	assert "<title>Увод</title>" in merged, "[!] The merged document lacks a translation of two.po."


def language_from_file_name(program, examples, folder):
	"""The language of a catalog in another folder is the catalog's name without the folder."""
	(folder / "sr").mkdir()
	(folder / "run").mkdir()
	shutil.copyfile(examples / "two.po", folder / "sr/sr.po")
	merged = xml2po(program, "-p", "../sr/sr.po", examples / "two.xml", folder=folder / "run").decode()
	assert re.search(r'<article[^>]* lang="sr"', merged), f"[!] Wrong language: {re.search('<article[^>]*>', merged).group(0)}"


CASES = {
	"extract-matches-catalog": extract_matches_catalog,
	"gs-mode-covers-catalog": gs_mode_covers_catalog,
	"merge-translates": merge_translates,
	"language-from-file-name": language_from_file_name,
}


def main():
	program, examples, case = sys.argv[1:]
	with tempfile.TemporaryDirectory() as folder:
		CASES[case](program, pathlib.Path(examples).resolve(), pathlib.Path(folder))


if __name__ == "__main__":
	main()
