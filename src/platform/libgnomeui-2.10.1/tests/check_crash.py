"""Checks the dialog that opens when a program crashes."""

import html
import os
import stat
import subprocess
import sys

segv, module, crashes = sys.argv[1:]
RESPONSE_CLOSE, RESPONSE_BUG_BUDDY, RESPONSE_DEBUG, RESPONSE_RESTART = range(4)

home = os.environ["HOME"]
bin_folder = os.path.join(home, "bin")
os.makedirs(bin_folder)
log = os.path.join(home, "log")


def add_program(name):
	"""Adds a program that writes down its arguments."""
	path = os.path.join(bin_folder, name)
	with open(path, "w") as script:
		script.write('#!/bin/sh\nprintf "%s\\n" "$0" "$@" > "' + log + '.new"\nmv "' + log + '.new" "' + log + '"\n')
	os.chmod(path, stat.S_IRWXU)
	return path


def run(command, response):
	env = dict(os.environ, PATH=bin_folder + ":" + os.environ["PATH"], GTK_MODULES=module,
		CRASH_RESPONSE=str(response), GNOME_DEBUGGER="test-debugger", GNOME_DISABLE_CRASH_DIALOG="0")
	if os.path.exists(log):
		os.remove(log)
	result = subprocess.run(command, env=env, stdout=subprocess.PIPE, text=True, timeout=20)
	return result


def wait_for_log():
	for _ in range(200):
		if os.path.exists(log):
			with open(log) as lines:
				return lines.read().split("\n")[:-1]
		subprocess.run(["sleep", "0.05"])
	sys.exit("The program didn't run.")


debugger = add_program("test-debugger")
buddy = add_program("bug-buddy")

# The name holds what a format, a markup text and a shell give a meaning to.
name = "100%s <b>&\"$(x)"
program = add_program(name)

result = run([segv, name, "11", "1.5"], RESPONSE_CLOSE)
assert result.returncode == 0, result
assert f'"{html.escape(name)}"' in result.stdout, result
assert not os.path.exists(log)

result = run([segv, name, "11", "1.5"], RESPONSE_DEBUG)
arguments = wait_for_log()
assert arguments[:2] == [debugger, "--appname=" + name], arguments
assert arguments[2].startswith("--pid=") and arguments[3:] == ["--package-ver=1.5"], arguments

run([segv, name, "11"], RESPONSE_BUG_BUDDY)
arguments = wait_for_log()
assert arguments[0] == buddy and len(arguments) == 3, arguments

run([segv, name, "11", "1.5"], RESPONSE_RESTART)
assert wait_for_log() == [program]

# A program that crashes opens the dialog.
os.symlink(segv, os.path.join(bin_folder, "gnome_segv2"))
result = run([crashes], RESPONSE_CLOSE)
assert result.returncode == 1, result
assert '"crashes"' in result.stdout, result

# A crash can come while the display doesn't answer, and the program must still end.
result = run([crashes, "silent-display"], RESPONSE_CLOSE)
assert result.returncode == 1, result
assert '"crashes"' in result.stdout, result
