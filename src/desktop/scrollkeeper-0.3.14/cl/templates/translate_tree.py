#!/usr/bin/env python3
"""Writes the category tree in every language.

Usage: translate_tree.py <msgfmt> <tree> <po directory> <output directory>
"""

import gettext
import io
import pathlib
import subprocess
import sys
import xml.etree.ElementTree as ElementTree


def translate(parent, translations, code):
	"""Translates the titles. The English titles on a section's path make up its code."""
	for section in parent.findall("sect"):
		title = section.find("title")
		section_code = code + title.text
		section.set("categorycode", section_code)
		title.text = translations.gettext(title.text)
		translate(section, translations, section_code)


msgfmt, tree, po_dir, output = sys.argv[1:]
linguas = pathlib.Path(po_dir, "LINGUAS").read_text(encoding="utf-8").split()
for language in ["C", *linguas]:
	translations = gettext.NullTranslations()
	if language != "C":
		compiled = subprocess.run([msgfmt, "-o", "-", f"{po_dir}/{language}.po"], check=True, stdout=subprocess.PIPE)
		translations = gettext.GNUTranslations(io.BytesIO(compiled.stdout))

	document = ElementTree.parse(tree)
	translate(document.getroot(), translations, "")
	directory = pathlib.Path(output, language)
	directory.mkdir(parents=True, exist_ok=True)
	document.write(directory / "scrollkeeper_cl.xml", encoding="utf-8", xml_declaration=True)
