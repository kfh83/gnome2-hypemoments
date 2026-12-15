"""Check that gnome-doc-build builds the sample manual as gnome-doc-utils.make would.

Usage: check_doc_build.py <gnome-doc-build> <sample folder> <stylesheet> <case>
"""
import pathlib
import re
import shutil
import subprocess
import sys
import tempfile

HELP_DIR = "/usr/share/gnome/help"
OMF_DIR = "/usr/share/omf"
LANGUAGES = ["de", "fr"]


def build(program, source, folder, *extra):
	command = [sys.executable, program, "--module", "sample", "--source", source,
	           "--output", folder / "sample", "--omf-output", folder,
	           "--help-dir", HELP_DIR, "--omf-dir", OMF_DIR,
	           "--entities", "legal.xml", "--includes", "part.xml",
	           "--figures", "figures/shot.png", "figures/other.png",
	           "--languages", *LANGUAGES, *extra]
	result = subprocess.run(list(map(str, command)), capture_output=True)
	assert result.returncode == 0, f"[!] gnome-doc-build failed: {result.stderr.decode()}"
	return folder / "sample"


def translates_manual(program, source, stylesheet, folder):
	manual = build(program, source, folder)
	main = (manual / "de/sample.xml").read_text(encoding="utf-8")
	assert re.search(r'<article[^>]* lang="de"', main), "[!] The German manual doesn't name its language."
	assert "Hallo Welt." in main, "[!] The German manual lacks its translation."
	assert "Zweiter Teil" in (manual / "de/part.xml").read_text(encoding="utf-8"), "[!] The included file isn't translated."
	assert not (manual / "de/legal.xml").exists(), "[!] An entity file was copied into a translation."


def figures_fall_back_to_c(program, source, stylesheet, folder):
	manual = build(program, source, folder)
	assert (manual / "de/figures/shot.png").read_bytes() == (source / "de/figures/shot.png").read_bytes(), \
		"[!] The German figure was not used."
	for language in ["C", "fr"]:
		assert (manual / language / "figures/shot.png").read_bytes() == (source / "C/figures/shot.png").read_bytes(), \
			f"[!] The {language} manual lacks the C figure."
	for language in ["C"] + LANGUAGES:
		assert (manual / language / "figures/other.png").exists(), f"[!] The {language} manual lacks figures/other.png."


def writes_omf_per_language(program, source, stylesheet, folder):
	build(program, source, folder)
	for language in ["C"] + LANGUAGES:
		omf = (folder / f"sample-{language}.omf").read_text(encoding="utf-8")
		url = f"file://{HELP_DIR}/sample/{language}/sample.xml"
		assert f'<identifier url="{url}"/>' in omf, f"[!] sample-{language}.omf doesn't point at {url}."
		assert f'<language code="{language}"/>' in omf, f"[!] sample-{language}.omf names the wrong language."


def no_omf_without_template(program, source, stylesheet, folder):
	copy = folder / "source"
	shutil.copytree(source, copy)
	(copy / "sample.omf.in").unlink()
	(folder / "out").mkdir()
	build(program, copy, folder / "out")
	assert not list((folder / "out").glob("*.omf")), "[!] OMF files were written without sample.omf.in."


def prefers_built_file(program, source, stylesheet, folder):
	built = folder / "part.xml"
	built.write_text('<sect1 id="part"><title>Built part</title><para>Built text.</para></sect1>\n', encoding="utf-8")
	(folder / "out").mkdir()
	manual = build(program, source, folder / "out", "--built", built)
	assert (manual / "C/part.xml").read_bytes() == built.read_bytes(), "[!] The source file was used over the built one."


def writes_stylesheet_pages(program, source, stylesheet, folder):
	manual = build(program, source, folder, "--xsldoc", stylesheet)
	page = pathlib.Path(stylesheet).stem + ".xml"
	assert (manual / "C" / page).stat().st_size > 0, f"[!] The page {page} is empty or missing."
	for language in LANGUAGES:
		assert (manual / language / page).exists(), f"[!] The {language} manual lacks the page {page}."


CASES = {
	"translates-manual": translates_manual,
	"figures-fall-back-to-c": figures_fall_back_to_c,
	"writes-omf-per-language": writes_omf_per_language,
	"no-omf-without-template": no_omf_without_template,
	"prefers-built-file": prefers_built_file,
	"writes-stylesheet-pages": writes_stylesheet_pages,
}


def main():
	program, source, stylesheet, case = sys.argv[1:]
	with tempfile.TemporaryDirectory() as folder:
		CASES[case](program, pathlib.Path(source), stylesheet, pathlib.Path(folder))


if __name__ == "__main__":
	main()
