"""Check that db2html formats text in the language of the document.

Usage: check_db2html.py <db2html stylesheet>
"""
import pathlib
import subprocess
import sys
import tempfile

DOCUMENT = '<?xml version="1.0"?>\n<article lang="{}"><title>T</title><para><quote>Zitat</quote></para></article>\n'
EXPECTED = {"C": "“Zitat”", "de": "„Zitat”"}


def main():
	stylesheet = pathlib.Path(sys.argv[1]).resolve()
	with tempfile.TemporaryDirectory() as folder:
		for language, quoted in EXPECTED.items():
			document = pathlib.Path(folder) / f"{language}.xml"
			document.write_text(DOCUMENT.format(language), encoding="utf-8")
			result = subprocess.run(["xsltproc", stylesheet, document], cwd=folder, capture_output=True)
			assert result.returncode == 0, f"[!] db2html failed for {language}: {result.stderr.decode()}"
			assert quoted in result.stdout.decode(), f"[!] The {language} quote isn't {quoted}."


if __name__ == "__main__":
	main()
