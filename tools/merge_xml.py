#!/usr/bin/env python3
"""Add the translations to an XML file.

Usage: merge_xml.py <msgfmt> <po directory> <input> <output>

An element whose name starts with "_" holds text for translation. It loses the "_", and a copy in each language
follows it, with the language in xml:lang.
"""

import copy
import gettext
import io
import pathlib
import subprocess
import sys
import xml.etree.ElementTree as ElementTree

LANGUAGE = "{http://www.w3.org/XML/1998/namespace}lang"


class Builder(ElementTree.TreeBuilder):
	"""Remembers the document type, which ElementTree leaves out."""

	doctype_line = ""

	def doctype(self, name, public_id, system_id):
		if public_id:
			self.doctype_line = f'<!DOCTYPE {name} PUBLIC "{public_id}" "{system_id}">\n'
		elif system_id:
			self.doctype_line = f'<!DOCTYPE {name} SYSTEM "{system_id}">\n'


class NoTranslation(gettext.NullTranslations):
	def gettext(self, message):
		return None


def load_translations(msgfmt, po_dir):
	"""The translations by language, in the order of the LINGUAS file"""
	translations = {}
	for language in pathlib.Path(po_dir, "LINGUAS").read_text(encoding="utf-8").split():
		compiled = subprocess.run([msgfmt, "-o", "-", f"{po_dir}/{language}.po"], check=True, stdout=subprocess.PIPE)
		translations[language] = gettext.GNUTranslations(io.BytesIO(compiled.stdout))
		translations[language].add_fallback(NoTranslation())
	return translations


def merge(parent, translations):
	children = list(parent)
	for child in children:
		parent.remove(child)
	for child in children:
		parent.append(child)
		merge(child, translations)
		if "_value" in child.attrib:
			original = child.attrib.pop("_value")
			child.set("value", original)
			attr_name = child.attrib.get("name")
			if attr_name:
				for language, catalog in translations.items():
					text = catalog.gettext(original) if original else None
					if text is None:
						continue
					translated = copy.deepcopy(child)
					translated.set("name", f"{attr_name}-{language}")
					translated.set("value", text)
					parent.append(translated)
		if not child.tag.startswith("_"):
			continue
		if len(child) > 0:
			sys.exit(f"[!] <{child.tag}> holds other elements, so its text can't be translated.")

		child.tag = child.tag[1:]
		child.text = " ".join((child.text or "").split())
		for language, catalog in translations.items():
			# None stands for a missing translation. The empty text is the key of the catalog's header.
			text = catalog.gettext(child.text) if child.text else None
			if text is None:
				continue
			translated = copy.deepcopy(child)
			translated.set(LANGUAGE, language)
			translated.text = text
			parent.append(translated)


def main():
	msgfmt, po_dir, source, output = sys.argv[1:]
	builder = Builder()
	root = ElementTree.parse(source, ElementTree.XMLParser(target=builder)).getroot()
	merge(root, load_translations(msgfmt, po_dir))
	with open(output, "w", encoding="utf-8") as file:
		file.write('<?xml version="1.0" encoding="UTF-8"?>\n')
		file.write(builder.doctype_line)
		file.write(ElementTree.tostring(root, encoding="unicode") + "\n")


if __name__ == "__main__":
	main()
