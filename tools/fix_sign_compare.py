#!/usr/bin/env python3
"""Make counters unsigned where Clang's -Wsign-compare reports a comparison with an unsigned value.

Reads a build log. A counter is changed only when it is a plain local variable with a declaration of its own,
it is never compared with zero from below, decremented or set to a negative value, and no pointer to it is taken.
Every other report is listed for a manual fix.
"""
import argparse
import pathlib
import re

REPORT = re.compile(r"^(?P<file>[^\s:]+):(?P<line>\d+):(?P<col>\d+): (?:warning|error): comparison of integers of "
                    r"different signs: '(?P<left>[^']+)'(?: \(aka '(?P<left_aka>[^']+)'\))? and "
                    r"'(?P<right>[^']+)'(?: \(aka '(?P<right_aka>[^']+)'\))?")
SIGNED = r"(?:const\s+)?(?:int|gint|gint32|long|glong|CORBA_long)"
UNSIGNED = {"unsigned int": "guint", "unsigned long": "gsize"}


def function_bounds(lines, index):
	start = index
	while start > 0 and not lines[start].startswith("{"):
		start -= 1
	end = index
	while end < len(lines) - 1 and not lines[end].startswith("}"):
		end += 1
	return start, end


def unsigned_name(name, aka):
	plain = (aka or name).removeprefix("const ")
	return UNSIGNED.get(plain)


def fix(lines, match):
	index, column = int(match["line"]) - 1, int(match["col"]) - 1
	line = lines[index]
	left_unsigned = unsigned_name(match["left"], match["left_aka"])
	right_unsigned = unsigned_name(match["right"], match["right_aka"])
	if right_unsigned:
		operand = re.search(r"(?<![\w.>\])*])(\w+)\s*$", line[:column])
	else:
		operand = re.match(r"[<>=!]=?\s*(\w+)(?![\w.(\[]|->)", line[column:])
	if not operand or operand[1].isdigit():
		return "the signed side is not a plain variable"

	name = operand[1]
	start, end = function_bounds(lines, index)
	body = "\n".join(lines[start:end])
	if re.search(rf"\b{name}\s*(>=\s*0|<\s*0|=\s*-|-=|--|>\s*-)|--\s*{name}\b|&\s*{name}\b", body):
		return f"{name} may go negative or has its address taken"

	for number in range(index, start, -1):
		declaration = re.match(rf"^(\s+){SIGNED}(\s+){name}(\s*=\s*[^,;]+)?;", lines[number])
		if declaration:
			wanted = right_unsigned or left_unsigned
			old = re.match(rf"^(\s+)({SIGNED}\s+){name}\b", lines[number])
			padded = f"{wanted} " if old[2].count(" ") < 2 else f"{wanted} ".ljust(len(old[2]))
			lines[number] = old[1] + padded + lines[number][old.end(2):]
			return None
	if re.search(rf"^\s+(?:guint|gsize)\s+{name}\b", body, re.M):
		return None
	return f"{name} has no declaration of its own"


def main():
	parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
	parser.add_argument("log", type=pathlib.Path)
	parser.add_argument("build", type=pathlib.Path, help="the folder the paths in the log are relative to")
	args = parser.parse_args()

	reports = {match.group(0): match for line in args.log.read_text(errors="replace").splitlines()
	           if (match := REPORT.match(line))}
	files = {}
	fixed = 0
	for match in reports.values():
		path = (args.build / match["file"]).resolve()
		lines = files.setdefault(path, path.read_text(encoding="latin-1").split("\n"))
		problem = fix(lines, match)
		if problem:
			print(f"{path}:{match['line']}: {problem}: {lines[int(match['line']) - 1].strip()}")
		else:
			fixed += 1
	for path, lines in files.items():
		path.write_text("\n".join(lines), encoding="latin-1")
	print(f"{fixed} of {len(reports)} reports fixed")


if __name__ == "__main__":
	main()
