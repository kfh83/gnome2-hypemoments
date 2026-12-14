"""Prints the links that give the icons of this theme their modern names.

Usage: modern_links.py <icon-names.txt> <theme/folder>...

Each line has a folder under share/icons, the name of a link in it and what the link points to. The links go into the gnome
theme even when the icon is in hicolor, where a modern name could hide the icon of another program.
"""
import os
import sys
from pathlib import Path

source = Path(__file__).parent
names = {}
for line in open(sys.argv[1], encoding="utf-8"):
	if line.strip() and not line.startswith("#"):
		modern, *old = line.split()
		names[modern] = old

# The icon files of each size
icons = {}
for folder in sys.argv[2:]:
	theme, size, category = folder.split("/", 2)
	for icon in (source / size / category).iterdir():
		if icon.suffix in (".png", ".svg"):
			icons.setdefault(size, {})[icon.stem] = (theme, category, icon)

MIME = "gnome-mime-"
for size, files in icons.items():
	links = {modern: next((name for name in old if name in files), None) for modern, old in names.items()}
	# The modern name of a type's icon is the type itself.
	for name in files:
		if name.startswith(MIME) and "-" in name.removeprefix(MIME):
			links[name.removeprefix(MIME)] = name

	for modern, old in sorted(links.items()):
		if old is None or modern in files:
			continue
		theme, category, icon = files[old]
		folder = f"gnome/{size}/{category}"
		target = os.path.relpath(f"{theme}/{size}/{category}", folder)
		suffixes = [icon.suffix]
		# What GTK needs to know about the places of text and emblems on an icon
		if icon.with_suffix(".icon").exists():
			suffixes.append(".icon")
		for suffix in suffixes:
			print(folder, modern + suffix, os.path.normpath(f"{target}/{old}{suffix}"))
