"""Registers manuals in a database of its own and checks what the programs make of them."""

import os
import pathlib
import shutil
import subprocess
import sys
import tempfile
import unittest
import xml.etree.ElementTree as ElementTree

programs = pathlib.Path(sys.argv.pop(1))
state = programs / "state"
database = state / "database"

MANUAL = """<?xml version="1.0"?>
<!DOCTYPE article PUBLIC "-//OASIS//DTD DocBook XML V4.2//EN" "http://www.oasis-open.org/docbook/xml/4.2/docbookx.dtd">
<article id="index"><title>Manual</title><sect1 id="first"><title>First section</title><para>Text</para></sect1></article>
"""
OMF = """<?xml version="1.0"?>
{doctype}<omf><resource><creator>Someone</creator><title>{title}</title><date>2005-01-01</date><subject category="{category}"/>
<format mime="text/xml"/><identifier url="{url}"/><language code="{language}"/>{relation}</resource></omf>
"""
DOCTYPE = ('<!DOCTYPE omf PUBLIC "-//OMF//DTD Scrollkeeper OMF Variant V1.0//EN" '
	'"http://scrollkeeper.sourceforge.net/dtds/scrollkeeper-omf-1.0/scrollkeeper-omf.dtd">\n')


class ScrollKeeperTest(unittest.TestCase):
	def setUp(self):
		shutil.rmtree(state, ignore_errors=True)
		(state / "omf").mkdir(parents=True)
		folder = tempfile.TemporaryDirectory()
		self.addCleanup(folder.cleanup)
		self.folder = pathlib.Path(folder.name)
		self.manual = self.folder / "manual.xml"
		self.manual.write_text(MANUAL)

	def omf(self, path="manual-C.omf", title="Manual", category="GNOME|Games", url=None, language="C", series="series-1", doctype=""):
		"""Writes an OMF file. A relative path is below the default OMF directory."""
		path = state / "omf" / path
		path.parent.mkdir(parents=True, exist_ok=True)
		relation = f'<relation seriesid="{series}"/>' if series else ""
		path.write_text(OMF.format(doctype=doctype, title=title, category=category, url=url or f"file:{self.manual}", language=language,
			relation=relation), encoding="utf-8")
		return path

	def run_program(self, name, *args, status=0, **environment):
		variables = {"LC_ALL": "C", "TMPDIR": str(self.folder), **environment}
		inherited = {name: value for name, value in os.environ.items() if name not in ("LANGUAGE", "OMF_DIR")}
		result = subprocess.run([programs / name, *args], env=inherited | variables, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
		self.assertEqual(result.returncode, status, result.stdout + result.stderr)
		return result

	def docs(self, path=database / "C/scrollkeeper_cl.xml"):
		"""The listed documents: the code of the section, the title and the URL"""
		return [(section.get("categorycode"), doc.findtext("doctitle"), doc.findtext("docsource"))
			for section in ElementTree.parse(path).iter("sect") for doc in section.findall("doc")]

	def titles(self, *args):
		return [title for _, title, _ in self.docs(*args)]

	def test_register(self):
		self.omf()
		self.run_program("scrollkeeper-update")
		self.assertEqual(self.docs(), [("GNOMEGames", "Manual", f"file:{self.manual}")])
		self.assertIn("First section", (database / "TOC/0").read_text())
		extended = (database / "C/scrollkeeper_extended_cl.xml").read_text()
		self.assertIn("First section", extended)

	def test_contents_in_another_database(self):
		other = self.folder / "other database"
		self.run_program("scrollkeeper-install", "-p", other, self.omf())
		self.assertIn("First section", (other / "C/scrollkeeper_extended_cl.xml").read_text())
		self.assertFalse(database.exists())

	def test_title_with_markup_characters(self):
		self.omf(title="Cut &amp; Paste &lt;1&gt;")
		self.run_program("scrollkeeper-update")
		self.assertEqual(self.titles(), ["Cut & Paste <1>"])

	def test_empty_and_long_titles(self):
		self.omf("a.omf", title="")
		self.omf("b.omf", title="x" * 5000)
		self.run_program("scrollkeeper-update")
		self.assertEqual(self.titles(), ["", "x" * 5000])

	def test_url_is_not_a_command(self):
		mark = self.folder / "mark"
		self.omf(url=f"/missing/$(touch {mark})")
		self.run_program("scrollkeeper-update")
		self.assertFalse(mark.exists())

	def test_paths_with_spaces(self):
		self.manual = self.folder / "a manual.xml"
		self.manual.write_text(MANUAL)
		path = self.omf("some folder/a manual.omf")
		self.run_program("scrollkeeper-update")
		self.assertEqual(len(self.docs()), 1)
		self.assertEqual(self.run_program("scrollkeeper-get-toc-from-docpath", self.manual).stdout, f"{database}/TOC/0\n")
		self.run_program("scrollkeeper-uninstall", path)
		self.assertEqual(self.docs(), [])

	def test_long_database_path(self):
		other = self.folder / ("x" * 200) / ("y" * 200)
		self.run_program("scrollkeeper-install", "-p", other, self.omf())
		self.assertEqual(len(self.docs(other / "C/scrollkeeper_cl.xml")), 1)

	def test_dtd_without_network(self):
		self.omf("a.omf", doctype=DOCTYPE)
		self.omf("b.omf", doctype=DOCTYPE)
		self.assertEqual(self.run_program("scrollkeeper-update").stderr, "")
		self.assertEqual(self.titles(), ["Manual", "Manual"])

	def test_unlisted_manuals_are_reported(self):
		self.omf("category.omf", category="GNOME|Spiele")
		self.omf("series.omf", series=None)
		self.omf("language.omf", language="../de")
		messages = self.run_program("scrollkeeper-update", "-v").stderr
		self.assertEqual(self.docs(), [])
		self.assertRegex(messages, r"category\.omf: unknown category: GNOME\|Spiele")
		self.assertRegex(messages, r"series\.omf: not listed")
		self.assertRegex(messages, r"language\.omf: cannot be listed under the language: \.\./de")

	def test_language_without_category_names(self):
		self.omf("a.omf", title="Eskuliburua", language="eu")
		self.omf("b.omf", title="Second", language="eu.UTF-8")
		self.run_program("scrollkeeper-update")
		path = self.run_program("scrollkeeper-get-content-list", "eu_ES.UTF-8", LC_ALL="", LANGUAGE="eu_ES.UTF-8").stdout.strip()
		self.assertCountEqual(self.titles(path), ["Eskuliburua", "Second"])
		self.assertIn("Games", [title.text for title in ElementTree.parse(path).iter("title")])

	def test_invalid_omf_file(self):
		path = self.omf()
		path.write_text("<omf><resource/></omf>")
		self.run_program("scrollkeeper-install", path, status=1)
		self.assertIn("OMF validation error", (state / "scrollkeeper.log").read_text())

	def test_update_follows_the_files(self):
		path = self.omf(title="First")
		self.run_program("scrollkeeper-update")
		self.omf(title="Second")
		os.utime(path, (1, 1))
		self.run_program("scrollkeeper-update")
		self.assertEqual(self.titles(), ["Second"])
		path.unlink()
		self.run_program("scrollkeeper-update")
		self.assertEqual(self.docs(), [])
		self.assertEqual([*(database / "TOC").iterdir(), *(database / "index").iterdir()], [])

	def test_earlier_directory_wins(self):
		first, second = self.folder / "first", self.folder / "second"
		self.omf(second / "a.omf", title="From the second")
		self.run_program("scrollkeeper-update", "-o", f"{first}:{second}")
		self.assertEqual(self.titles(), ["From the second"])
		self.omf(first / "a.omf", title="From the first")
		self.run_program("scrollkeeper-update", "-o", f"{first}:{second}/")
		self.assertEqual(self.titles(), ["From the first"])
		self.run_program("scrollkeeper-update", "-o", f"{first}/:{second}")
		self.assertEqual(self.titles(), ["From the first"])

	def test_where_the_directories_come_from(self):
		folders = {name: self.folder / name for name in ("config", "environment", "option")}
		for name, folder in folders.items():
			self.omf(folder / f"{name}.omf", title=name)
		(state / "scrollkeeper.conf").write_text(f"# Comment\nOMF_DIR = {folders['config']}\n")

		for arguments, environment, expected in (
			([], {}, "config"),
			([], {"OMF_DIR": str(folders["environment"])}, "environment"),
			(["-o", folders["option"]], {"OMF_DIR": str(folders["environment"])}, "option"),
		):
			shutil.rmtree(database, ignore_errors=True)
			self.run_program("scrollkeeper-update", *arguments, **environment)
			self.assertEqual(self.titles(), [expected])

	def test_list_falls_back_to_other_languages(self):
		self.omf("both-C.omf", title="Both", series="both")
		self.omf("both-de.omf", title="Beide", series="both", language="de")
		self.omf("only-C.omf", title="Only English", series="only")
		self.run_program("scrollkeeper-update")
		path = self.run_program("scrollkeeper-get-content-list", "de_DE.UTF-8", LC_ALL="", LANGUAGE="de_DE.UTF-8").stdout.strip()
		self.assertCountEqual(self.titles(path), ["Beide", "Only English"])
		titles = [title.text for title in ElementTree.parse(path).iter("title")]
		self.assertIn("Spiele", titles)

	def test_temporary_files_take_turns(self):
		self.run_program("scrollkeeper-update")
		paths = [self.run_program("scrollkeeper-get-content-list", "C").stdout.strip() for _ in range(5)]
		self.assertEqual(len(set(paths)), 5)
		os.utime(paths[2], (1, 1))
		self.assertEqual(self.run_program("scrollkeeper-get-content-list", "C").stdout.strip(), paths[2])

	def test_foreign_temporary_directory(self):
		self.run_program("scrollkeeper-update")
		directory = pathlib.Path(self.run_program("scrollkeeper-get-content-list", "C").stdout).parent
		target = self.folder / "target"
		directory.rename(target)
		directory.symlink_to(target)
		before = sorted(target.iterdir())
		self.run_program("scrollkeeper-get-content-list", "C", status=1)
		self.assertEqual(sorted(target.iterdir()), before)

	def test_preinstall(self):
		output = self.folder / "new folder/manual.omf"
		self.run_program("scrollkeeper-preinstall", "/somewhere/manual.xml", self.omf(doctype=DOCTYPE), output)
		self.assertIn('url="file:/somewhere/manual.xml"', output.read_text())
		self.run_program("scrollkeeper-preinstall", "only", "two", status=1)

	def test_rebuild(self):
		self.omf()
		other = self.folder / "other database"
		other.mkdir()
		(other / "old").touch()
		self.run_program("scrollkeeper-rebuilddb", "-q", "-p", other)
		self.assertEqual(self.titles(other / "C/scrollkeeper_cl.xml"), ["Manual"])
		self.assertFalse((other / "old").exists())

	@unittest.skipUnless(shutil.which("osx") or shutil.which("sgml2xml"), "needs OpenSP")
	def test_sgml(self):
		manual = self.folder / "a manual.sgml"
		manual.write_text('<!DOCTYPE ARTICLE [ <!ELEMENT (ARTICLE|SECT1|TITLE|PARA) - O ANY> <!ATTLIST (ARTICLE|SECT1) ID ID #IMPLIED> ]>\n'
			'<ARTICLE ID="index"><TITLE>Manual</TITLE><SECT1 ID="first"><TITLE>First section</TITLE><PARA>Text</PARA></SECT1></ARTICLE>\n')
		output = self.folder / "toc"
		stylesheet = pathlib.Path(__file__).parent.parent / "extract/stylesheets/toc.xsl"
		self.run_program("scrollkeeper-extract", manual, stylesheet, output)
		self.assertIn("First section", output.read_text())


if __name__ == "__main__":
	unittest.main()
