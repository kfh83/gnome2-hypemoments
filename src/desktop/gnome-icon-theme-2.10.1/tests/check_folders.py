"""Checks that GTK can find every icon: the index of its theme has to name its folder.

Usage: check_folders.py <index of the gnome theme> <theme/folder>...
"""
import configparser
import os
import sys
from pathlib import Path


def read_index(path):
	index = configparser.RawConfigParser()
	index.optionxform = str
	index.read(path, encoding="utf-8")
	return index


indexes = {"gnome": read_index(sys.argv[1])}
for folder in os.environ.get("XDG_DATA_DIRS", "/usr/local/share:/usr/share").split(":"):
	hicolor = Path(folder, "icons/hicolor/index.theme")
	if hicolor.is_file():
		indexes["hicolor"] = read_index(hicolor)
		break

errors = []
for installed in sys.argv[2:]:
	theme, folder = installed.split("/", 1)
	if theme in indexes:
		index = indexes[theme]
		if folder not in index["Icon Theme"]["Directories"].split(",") or folder not in index:
			errors.append(f"The index of {theme} doesn't name {folder}.")

source = Path(__file__).parent.parent
# Every folder with icons is installed.
installed = {folder.split("/", 1)[1] for folder in sys.argv[2:]}
errors += [f"{folder} isn't installed." for folder in {str(icon.parent.relative_to(source)) for icon in source.rglob("*.png")} - installed]

names = indexes["gnome"]["Icon Theme"]
if names["Name"] != "GNOME" or names.get("Comment[de]") is None:
	errors.append("The index has no translated names.")

sys.exit("\n".join(errors) or 0)
