"""Prints the links that give the icons of a theme their modern names.

Usage: modern_links.py <icon-names.txt> <theme> <source folder> [<installed theme/folder>...]

Each line has a folder under share/icons, the name of a link in it and what the link points to. All links go into the given
theme, even when the icon is installed in hicolor, where a modern name could hide the icon of another program.
Without a list of folders, the source folder is laid out like the installed theme.
"""
import os
import sys
from pathlib import Path

link_theme, source = sys.argv[2], Path(sys.argv[3])
names = {}
for line in open(sys.argv[1], encoding="utf-8"):
	if line.strip() and not line.startswith("#"):
		modern, *old = line.split()
		names[modern] = old

# The icon files of each size
icons = {}
for folder in sys.argv[4:] or sorted({f"{link_theme}/{icon.parent.relative_to(source)}" for icon in source.glob("*/*/*")}):
	theme, size, category = folder.split("/", 2)
	for icon in (source / size / category).iterdir():
		if icon.suffix in (".png", ".svg"):
			icons.setdefault(size, {})[icon.stem] = (theme, category, icon)
	# More names of the icons in the folder, which the build makes into links
	aliases = source / size / category / "symlinks.dat"
	for line in aliases.read_text().splitlines() if aliases.exists() else ():
		if ":" in line and not line.startswith("#"):
			for name in line.split(":")[1].split():
				icon = aliases.with_name(name)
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
		folder = f"{link_theme}/{size}/{category}"
		target = os.path.relpath(f"{theme}/{size}/{category}", folder)
		suffixes = [icon.suffix]
		# What GTK needs to know about the places of text and emblems on an icon
		if icon.with_suffix(".icon").exists():
			suffixes.append(".icon")
		for suffix in suffixes:
			print(folder, modern + suffix, os.path.normpath(f"{target}/{old}{suffix}"))
