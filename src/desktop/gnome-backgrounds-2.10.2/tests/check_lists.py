"""Check that the background lists name every picture once, with settings the background capplet knows.

Usage: check_lists.py <source folder> <installed picture folder> <list>...
"""

import pathlib
import re
import sys
import xml.etree.ElementTree as ElementTree

LANGUAGE = "{http://www.w3.org/XML/1998/namespace}lang"
OPTIONS = {"wallpaper", "centered", "scaled", "stretched", "none"}
SHADE_TYPES = {"solid", "horizontal-gradient", "vertical-gradient"}


def check_wallpaper(wallpaper, languages):
	names = {name.get(LANGUAGE): name.text for name in wallpaper.findall("name")}
	assert names.get(None), "no untranslated name"
	assert len(names) == len(wallpaper.findall("name")), f"two names in one language: {names[None]}"
	assert set(names) - {None} <= languages, f"unknown language: {names[None]}"
	assert len(names) > 1, f"no translations: {names[None]}"

	assert wallpaper.findtext("options") in OPTIONS, names[None]
	assert wallpaper.findtext("shade_type", "solid") in SHADE_TYPES, names[None]
	for color in ("pcolor", "scolor"):
		assert re.fullmatch("#[0-9A-F]{6}", wallpaper.findtext(color, "#000000")), names[None]


def main():
	source, installed, *lists = map(pathlib.Path, sys.argv[1:])
	languages = set((source / "po/LINGUAS").read_text(encoding="utf-8").split())
	listed = []
	for path in lists:
		assert "<!DOCTYPE wallpapers" in path.read_text(encoding="utf-8"), path
		for wallpaper in ElementTree.parse(path).getroot().findall("wallpaper"):
			check_wallpaper(wallpaper, languages)
			listed.append(source / pathlib.Path(wallpaper.findtext("filename")).relative_to(installed))
	pictures = [path for suffix in ("jpg", "png") for path in source.glob(f"*/*.{suffix}")]
	assert sorted(listed) == sorted(pictures), set(listed) ^ set(pictures)


main()
