"""Run orbit-idl-2 for a build rule, check that it wrote the expected files, and rename identifiers in them."""
import argparse
import pathlib
import subprocess
import sys


def pair(text):
	old, new = text.split("=", 1)
	return old, new


def main():
	split = sys.argv.index("--")
	parser = argparse.ArgumentParser(description=__doc__)
	parser.add_argument("compiler")
	parser.add_argument("--rename", type=pair, action="append", default=[], metavar="OLD=NEW")
	parser.add_argument("--rename-skels", type=pair, action="append", default=[], metavar="OLD=NEW",
	                    help="applied to the skeletons after the other renames")
	parser.add_argument("idl")
	parser.add_argument("outputs", nargs="+", type=pathlib.Path)
	args = parser.parse_args(sys.argv[1:split])

	for output in args.outputs:
		output.unlink(missing_ok=True)

	command = [args.compiler, *sys.argv[split + 1:], "--output-dir", str(args.outputs[0].parent), args.idl]
	result = subprocess.run(command, stdout=subprocess.DEVNULL)
	if result.returncode:
		return result.returncode

	for output in args.outputs:
		text = original = output.read_text()
		renames = args.rename + (args.rename_skels if output.name.endswith("-skels.c") else [])
		for old, new in renames:
			text = text.replace(old, new)
		if text != original:
			output.write_text(text)
	return 0


if __name__ == "__main__":
	sys.exit(main())
