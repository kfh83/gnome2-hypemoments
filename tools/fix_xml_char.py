#!/usr/bin/env python3
"""Add the casts between char and xmlChar strings that clang's -Wpointer-sign asks for.

Usage: fix_xml_char.py <build.log> <build directory>

The log must come from a build of the current sources, because the casts go to the columns it names.
"""
import pathlib
import re
import sys

WARNING = re.compile(r"^(\S+?):(\d+):(\d+): (?:warning|error): (.*) \[-W(?:error,-W)?pointer-sign\]$")


def cast_for(message):
	if re.search(r"parameter of type '(const )?xmlChar \*", message):
		return "BAD_CAST "
	if re.search(r"parameter of type 'const (g?char) \*", message):
		return "(const char*) "
	if re.match(r"(assigning to|initializing) '(const )?g?char \*'.* '(const )?xmlChar \*'", message):
		return "(char*) "
	return None


def main():
	log, build = pathlib.Path(sys.argv[1]), pathlib.Path(sys.argv[2])
	casts = {}
	for line in log.read_text(errors="replace").splitlines():
		if match := WARNING.match(line):
			path, row, column, message = match.groups()
			cast = cast_for(message)
			if cast is None:
				print(f"left alone: {line}")
				continue
			casts[(build / path).resolve(), int(row), int(column)] = cast, message.startswith("assigning")

	# Going from the last column to the first keeps the remaining columns valid.
	sources = {}
	for (path, row, column), (cast, assignment) in sorted(casts.items(), reverse=True):
		lines = sources.setdefault(path, path.read_bytes().split(b"\n"))
		line, at = lines[row - 1], column - 1
		if assignment:
			at = line.index(b"=", at) + 1
			at += len(line[at:]) - len(line[at:].lstrip())
		lines[row - 1] = line[:at] + cast.encode() + line[at:]

	for path, lines in sources.items():
		path.write_bytes(b"\n".join(lines))
	print(f"added {len(casts)} casts in {len(sources)} files")


if __name__ == "__main__":
	main()
